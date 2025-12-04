# Printer POS System

A simple Point of Sale (POS) printer system connecting a Flask Web App to a C-based Printer Server via a shared MySQL database.

## Features
- **Web Interface**: Flask-based UI for inputting transactions.
- **Database**: Stores transactions in MySQL.
- **Printer Server**: C-based backend to handle ESC/POS printing via Serial/COM port.
- **License System**: XOR-encrypted license validation.
- **Configurable**: All ports and settings defined in `config.ini`.

## Prerequisites
- **Python 3.x**
- **GCC Compiler** (MinGW for Windows)
- **MySQL Server**
- **Python Libraries**: `flask`, `requests`, `mysql-connector-python`

## Installation

1.  **Database Setup**
    Create a database named `laundry_db` and run the following SQL:
    ```sql
    CREATE TABLE transaksi (
        id INT AUTO_INCREMENT PRIMARY KEY,
        trx VARCHAR(50),
        nama VARCHAR(100),
        layanan VARCHAR(100),
        harga DECIMAL(10, 2),
        created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
    );
    ```

2.  **Install Python Dependencies**
    ```bash
    pip install flask requests mysql-connector-python
    ```

3.  **Compile C Programs**
    ```bash
    gcc server_printer.c -o serverpos.exe -lws2_32
    gcc start.c -o start.exe
    ```

## Configuration (`config.ini`)
Create or edit `config.ini` in the root directory:
```ini
APP_PORT=5000
DB_HOST=localhost
DB_USER=root
DB_PASS=
DB_NAME=laundry_db
PRINTER_SERVER_PORT=8080
PRINTER_COM_PORT=COM4
PRINTER_BAUDRATE=460800
PRINTER_BYTESIZE=8
PRINTER_STOPBITS=0
PRINTER_PARITY=0
```

## License Generation
The system requires a valid `license.key` to run.

1.  Run the generator:
    ```bash
    python license_generator.py
    ```
2.  Enter the validity period in days (e.g., `30`) or `9999` for a lifetime license.
3.  The file `license.key` will be generated.

## Running the Application
Double-click `start.exe` or run it from the terminal:
```bash
start.exe
```
This will:
1.  Start `serverpos.exe` (Printer Server) in the background.
2.  Start `app.py` (Flask Web App) in the background.
3.  Open your default web browser to `http://localhost:5000`.
