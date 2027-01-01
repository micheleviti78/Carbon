/**
 ******************************************************************************
 * @file           web_server.cpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Jan. 2027
 * @brief          HTTP server for Carbon
 ******************************************************************************
 * @attention
 * Copyright (c) 2022-2027 Michele Viti.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */

#include <carbon/pin.hpp>

#include <lwip/api.h>
#include <lwip/err.h>
#include <lwip/ip_addr.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace CARBON {

namespace {

constexpr uint16_t HTTP_PORT = 80;
constexpr uint32_t REQUEST_BUFFER_SIZE = 1024;

/**
 * @brief Simple status webpage.
 */
constexpr char INDEX_HTML[] = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Carbon - LED Monitor</title>

<style>
    body {
        font-family: Arial, sans-serif;
        background: #17191f;
        color: #e5e7eb;
        margin: 0;
        padding: 30px 15px;
    }

    .container {
        max-width: 420px;
        margin: auto;
        background: #22252d;
        padding: 25px;
        border-radius: 12px;
    }

    h1 {
        text-align: center;
        margin-top: 0;
    }

    .led {
        display: flex;
        align-items: center;
        justify-content: space-between;
        padding: 15px;
        margin: 12px 0;
        background: #30343e;
        border-radius: 8px;
    }

    .indicator {
        width: 15px;
        height: 15px;
        border-radius: 50%;
        background: #555;
        box-shadow: none;
    }

    .indicator.on.blue {
        background: #2196f3;
        box-shadow: 0 0 12px #2196f3;
    }

    .indicator.on.green {
        background: #4caf50;
        box-shadow: 0 0 12px #4caf50;
    }

    .indicator.on.red {
        background: #f44336;
        box-shadow: 0 0 12px #f44336;
    }

    button {
        width: 100%;
        padding: 13px;
        margin-top: 15px;
        border: none;
        border-radius: 7px;
        background: #e53935;
        color: white;
        font-size: 16px;
        cursor: pointer;
    }

    button:hover {
        background: #c62828;
    }

    .state {
        display: flex;
        align-items: center;
        gap: 12px;
    }

    .status {
        text-align: center;
        font-size: 12px;
        color: #999;
        margin-top: 20px;
    }
</style>
</head>

<body>
<div class="container">

    <h1>Carbon</h1>
    <p style="text-align:center">LED Monitor</p>

    <div class="led">
        <span>Blue LED</span>
        <div class="state">
            <span id="blueText">OFF</span>
            <div id="blue" class="indicator blue"></div>
        </div>
    </div>

    <div class="led">
        <span>Green LED</span>
        <div class="state">
            <span id="greenText">OFF</span>
            <div id="green" class="indicator green"></div>
        </div>
    </div>

    <div class="led">
        <span>Red LED</span>
        <div class="state">
            <span id="redText">OFF</span>
            <div id="red" class="indicator red"></div>
        </div>
    </div>

    <button onclick="toggleRed()">Toggle red LED</button>

    <div id="connection" class="status">Connecting...</div>

</div>

<script>

function updateLed(name, state) {
    const indicator = document.getElementById(name);
    const text = document.getElementById(name + "Text");

    indicator.classList.toggle("on", state);
    text.textContent = state ? "ON" : "OFF";
}

async function updateStatus() {
    try {
        const response = await fetch("/api/status", {
            cache: "no-store"
        });

        if (!response.ok) {
            throw new Error("HTTP error");
        }

        const status = await response.json();

        updateLed("blue", status.blue);
        updateLed("green", status.green);
        updateLed("red", status.red);

        document.getElementById("connection").textContent =
            "Connected to Carbon";

    } catch (error) {
        document.getElementById("connection").textContent =
            "Connection lost";
    }
}

async function toggleRed() {
    try {
        await fetch("/api/red/toggle", {
            method: "POST"
        });

        updateStatus();

    } catch (error) {
        document.getElementById("connection").textContent =
            "Connection lost";
    }
}

updateStatus();
setInterval(updateStatus, 250);

</script>

</body>
</html>
)HTML";

/**
 * @brief Reads the actual LED state.
 *
 * LEDs are active-low on the supported boards.
 */
bool isLedOn(Led_TypeDef led) {
    return BSP_LED_GetState(led) == GPIO_PIN_RESET;
}

/**
 * @brief Sends an HTTP response.
 */
err_t sendResponse(struct netconn *conn, uint16_t status,
                   const char *contentType, const char *body) {

    char header[192];

    const int length =
        std::snprintf(header, sizeof(header),
                      "HTTP/1.1 %u %s\r\n"
                      "Content-Type: %s\r\n"
                      "Content-Length: %u\r\n"
                      "Connection: close\r\n"
                      "Cache-Control: no-store\r\n"
                      "\r\n",
                      status, status == 200 ? "OK" : "Not Found", contentType,
                      static_cast<unsigned>(std::strlen(body)));

    if (length <= 0 || static_cast<size_t>(length) >= sizeof(header)) {
        return ERR_BUF;
    }

    err_t err =
        netconn_write(conn, header, static_cast<size_t>(length), NETCONN_COPY);

    if (err != ERR_OK) {
        return err;
    }

    return netconn_write(conn, body, std::strlen(body), NETCONN_COPY);
}

/**
 * @brief Processes one HTTP request.
 */
void handleRequest(struct netconn *conn) {

    char request[REQUEST_BUFFER_SIZE]{};
    uint32_t used = 0;

    // Receive the HTTP headers. They can arrive in multiple netbufs.
    while (used < sizeof(request) - 1) {

        struct netbuf *buf = nullptr;

        if (netconn_recv(conn, &buf) != ERR_OK) {
            return;
        }

        if (buf == nullptr) {
            return;
        }

        const u16_t available = netbuf_len(buf);
        const u16_t remaining = static_cast<u16_t>(sizeof(request) - 1 - used);

        const u16_t count = available < remaining ? available : remaining;

        const u16_t copied = netbuf_copy_partial(buf, request + used, count, 0);

        used += copied;
        request[used] = '\0';

        netbuf_delete(buf);

        if (std::strstr(request, "\r\n\r\n") != nullptr) {
            break;
        }

        if (copied == 0) {
            return;
        }
    }

    // GET /
    if (std::strncmp(request, "GET / ", 6) == 0) {

        sendResponse(conn, 200, "text/html; charset=utf-8", INDEX_HTML);

        return;
    }

    // GET /api/status
    if (std::strncmp(request, "GET /api/status", 15) == 0) {

        char json[128];

        std::snprintf(json, sizeof(json),
                      "{\"blue\":%s,\"green\":%s,\"red\":%s}",
                      isLedOn(LED_BLUE) ? "true" : "false",
                      isLedOn(LED_GREEN) ? "true" : "false",
                      isLedOn(LED_RED) ? "true" : "false");

        sendResponse(conn, 200, "application/json", json);

        return;
    }

    // POST /api/red/toggle
    if (std::strncmp(request, "POST /api/red/toggle", 20) == 0) {

        BSP_LED_Toggle(LED_RED);

        sendResponse(conn, 200, "application/json", "{\"success\":true}");

        return;
    }

    sendResponse(conn, 404, "text/plain", "Not found");
}

} // namespace

/**
 * @brief Runs the HTTP server.
 *
 * This function is blocking and should run in a dedicated thread.
 *
 * @return lwIP error code.
 */
err_t webServerRun() {

    struct netconn *server = netconn_new(NETCONN_TCP);

    if (server == nullptr) {
        return ERR_MEM;
    }

    err_t err = netconn_bind(server, IP_ADDR_ANY, HTTP_PORT);

    if (err != ERR_OK) {
        netconn_delete(server);
        return err;
    }

    err = netconn_listen(server);

    if (err != ERR_OK) {
        netconn_delete(server);
        return err;
    }

    while (true) {

        struct netconn *client = nullptr;

        err = netconn_accept(server, &client);

        if (err != ERR_OK) {
            continue;
        }

        if (client == nullptr) {
            continue;
        }

        handleRequest(client);

        netconn_close(client);
        netconn_delete(client);
    }

    // Unreachable during normal operation.
    // Kept here for completeness.
    netconn_close(server);
    netconn_delete(server);

    return ERR_OK;
}

} // namespace CARBON
