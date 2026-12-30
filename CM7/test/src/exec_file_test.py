# test.py

print("Executing test.py")

counter = 10
value = 25

result = counter * value + 5
print("Result:", result)


def calculate(a, b):
    return (a + b) * 2


print("calculate(10, 20):", calculate(10, 20))

# Global variable and function should remain available
test_variable = "Script executed successfully"
