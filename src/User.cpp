#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

#include "User.h"
#include <iostream>
#include <regex>

using namespace std;

static bool readPassword(const string& prompt, string& password){
#ifdef _WIN32
    HANDLE handle = GetStdHandle(STD_INPUT_HANDLE);
    DWORD original;

    if(!GetConsoleMode(handle, &original) ||
       !SetConsoleMode(handle, original & ~ENABLE_ECHO_INPUT)){
        return false;
    }
#else
    termios original;

    if(tcgetattr(STDIN_FILENO, &original) != 0){
        return false;
    }

    termios hidden = original;
    hidden.c_lflag &= ~ECHO;

    if(tcsetattr(STDIN_FILENO, TCSANOW, &hidden) != 0){
        return false;
    }
#endif

    cout << prompt << flush;

    bool ok = static_cast<bool>(getline(cin, password));

#ifdef _WIN32
    bool restored = SetConsoleMode(handle, original) != 0;
#else
    bool restored = tcsetattr(
        STDIN_FILENO,
        TCSANOW,
        &original
    ) == 0;
#endif

    cout << '\n';

    return ok && restored;
}

void User::registerUser(Database& db){
    string name, username, password, confirm;

    cout << "\n=== USER REGISTRATION ===\n";

    // Full name input

    cout << "Full name: ";

    if(!getline(cin, name)){
        return;
    }

    if(name.find_first_not_of(" \t\r\n\f\v") == string::npos){
        cout << "Name cannot be blank.\n";
        return;
    }

    // Username input

    cout << "Username: ";

    if(!getline(cin, username)){
        return;
    }

    static const regex pattern("[A-Za-z0-9_]{3,60}");

    if(!regex_match(username, pattern)){
        cout << "Use 3-60 letters (A-Z, a-z), digits or underscores.\n";
        return;
    }

   // Password input and validation

while(true){
    if(!readPassword("Password: ", password)){
        cerr << "Password input failed.\n";
        return;
    }

    size_t characters = 0;

for(unsigned char ch : password){
    if((ch & 0xC0) != 0x80){
        ++characters;
    }
}

if(characters < 8){
    cout << "Password must be at least 8 characters.\n";
    continue;
}

    if(password.length() > 72){
        cout << "Password cannot exceed 72 characters.\n";
        continue;
    }

    if(password.find_first_not_of(" \t\r\n\f\v") == string::npos){
        cout << "Password cannot contain only spaces.\n";
        continue;
    }

    if(!readPassword("Confirm password: ", confirm)){
        cerr << "Password input failed.\n";
        return;
    }

    if(password != confirm){
        cout << "Passwords do not match. Please try again.\n";
        continue;
    }

    break;
}

    // Insert user into database

    auto result = db.execute(
        "INSERT INTO public.users (name, username, password_hash) "
        "VALUES ($1, $2, crypt($3, gen_salt('bf', 12))) "
        "ON CONFLICT (lower(username)) DO NOTHING "
        "RETURNING user_id",
        {name, username, password}
    );

    // Database error handling

    if(!result || PQresultStatus(result.get()) != PGRES_TUPLES_OK){
        const char* code = result
            ? PQresultErrorField(result.get(), PG_DIAG_SQLSTATE)
            : nullptr;

        if(code && string(code) == "22001"){
            cout << "Name cannot exceed 120 characters.\n";
        }
        else{
            cerr << "Registration failed. Check your database setup.\n";
        }

        return;
    }

    // Duplicate username handling

    if(PQntuples(result.get()) == 0){
        cout << "Username already taken.\n";
        return;
    }

    cout << "Account created successfully!\n";
}

optional<User> User::login(Database& db){
    string username, password;

    cout << "\n=== LOGIN ===\n";

    cout << "Username: ";

    if(!getline(cin, username)){
        return nullopt;
    }

    if(!readPassword("Password: ", password)){
        cerr << "Password input failed.\n";
        return nullopt;
    }

    if(password.empty() || password.size() > 72){
        cout << "Invalid username or password.\n";
        return nullopt;
    }

    auto result = db.execute(
        "SELECT user_id, name, username FROM public.users "
        "WHERE lower(username) = lower($1) "
        "AND password_hash = crypt($2, password_hash)",
        {username, password}
    );

    if(!result || PQresultStatus(result.get()) != PGRES_TUPLES_OK){
        cerr << "Login failed. Check the database connection.\n";
        return nullopt;
    }

    if(PQntuples(result.get()) != 1){
        cout << "Invalid username or password.\n";
        return nullopt;
    }

    return User(
        stoll(PQgetvalue(result.get(), 0, 0)),
        PQgetvalue(result.get(), 0, 1),
        PQgetvalue(result.get(), 0, 2)
    );
}