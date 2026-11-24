# E-Commerce (Qt6 + MySQL)

A minimal Qt6 Widgets application demonstrating a MySQL connection via the
QMYSQL driver.

## Build

    cmake -S . -B build -G Ninja
    cmake --build build

## Run

    ./build/e-commerce

Make sure the MySQL server is running and the credentials in
`src/DatabaseManager.cpp` match your setup.
