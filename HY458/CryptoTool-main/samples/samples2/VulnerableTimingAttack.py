def check_password(user_input):
    correct_password = "super_secret_password"

    # Insecure password comparison (timing attack vulnerability)
    if user_input == correct_password:
        return "Access Granted!"
    else:
        return "Access Denied!"

user_input = input("Enter password: ")
print(check_password(user_input))
