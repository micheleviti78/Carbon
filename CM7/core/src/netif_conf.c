/**
 ******************************************************************************
 * @file           netif_conf.c
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Nov. 2022
 * @brief          init and configuration Ethernet interface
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
#include <carbon/app_ethernet.h>
#include <carbon/diag.hpp>
#include <carbon/ethernetif.h>

#include <lwip/apps/mdns.h>
#include <lwip/init.h>
#include <lwip/netif.h>
#include <lwip/tcpip.h>

struct netif gnetif; /* network interface structure */

void netif_config(void) {
    tcpip_init(NULL, NULL);

    ip_addr_t ipaddr;
    ip_addr_t netmask;
    ip_addr_t gw;

#if LWIP_DHCP
    ip_addr_set_zero_ip4(&ipaddr);
    ip_addr_set_zero_ip4(&netmask);
    ip_addr_set_zero_ip4(&gw);
#else
    IP_ADDR4(&ipaddr, IP_ADDR0, IP_ADDR1, IP_ADDR2, IP_ADDR3);
    IP_ADDR4(&netmask, NETMASK_ADDR0, NETMASK_ADDR1, NETMASK_ADDR2,
             NETMASK_ADDR3);
    IP_ADDR4(&gw, GW_ADDR0, GW_ADDR1, GW_ADDR2, GW_ADDR3);
#endif /* LWIP_DHCP */

    /* add the network interface */
    netif_add(&gnetif, &ipaddr, &netmask, &gw, NULL, &carbon_lwip_init,
              &tcpip_input);

    /*  Registers the default network interface. */
    netif_set_default(&gnetif);

    ethernet_link_status_updated(&gnetif);

    // Initialize mDNS
    mdns_resp_init();

    err_t err = mdns_resp_add_netif(&gnetif, "carbon", 3600);

    if (err != ERR_OK) {
        RAW_DIAG(LWIP_DIAG "mDNS initialization failed: %d", err);
    } else {
        RAW_DIAG(LWIP_DIAG "mDNS hostname: carbon.local");
    }

#if LWIP_NETIF_LINK_CALLBACK
    netif_set_link_callback(&gnetif, ethernet_link_status_updated);

    osThreadDef(EthLink, carbon_lwip_link_thread, osPriorityNormal, 0,
                configMINIMAL_STACK_SIZE * 6);
    osThreadCreate(osThread(EthLink), &gnetif);
#endif

#if LWIP_DHCP
    /* Start DHCPClient */
    osThreadDef(DHCP, DHCP_Thread, osPriorityNormal, 0,
                configMINIMAL_STACK_SIZE * 6);
    osThreadCreate(osThread(DHCP), &gnetif);
#endif
}
