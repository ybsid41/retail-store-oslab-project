# Online Retail Store Management System

A web-based retail store management application developed as part of the **EGC 301P Operating Systems Lab** project.

The application uses **C, Apache HTTP Server, and MySQL** to implement a basic online retail management system while demonstrating operating system concepts such as process management, inter-process communication, synchronization, and file handling.

## Tech Stack

| Technology | Purpose |
|---|---|
| C | Backend application logic |
| Apache HTTP Server | Web server |
| CGI | Communication between Apache and C programs |
| MySQL | Database management |
| HTML, CSS, JavaScript | Frontend |
| Linux | Development and execution environment |
| Git | Version control |

## Architecture

The application follows a CGI-based architecture.

1. The user interacts with the application through a web browser.
2. Apache receives HTTP requests.
3. Apache executes the corresponding C CGI program.
4. The C program communicates with MySQL when database operations are required.
5. The program generates HTML output, which Apache returns to the browser.

```text
              User / Browser
                    |
                    | HTTP Request
                    v
              Apache Server
                    |
                    v
              C CGI Programs
                    |
                    v
               MySQL Database
                    |
                    v
             HTML Response
```

## Project Structure

```text
retail-store-oslab-project/
│
├── cgi-bin/             # C backend programs
│   ├── products.c
│   ├── admin.c
│   ├── cart.c
│   └── orders.c
│
├── public/              # Frontend
│   ├── index.html
│   ├── admin.html
│   ├── cart.html
│   └── style.css
│
├── database/
│   └── schema.sql
│
├── logs/                # Application logs
│
├── docs/                # Report and screenshots
│
├── Makefile
├── README.md
└── .gitignore
```

## Prerequisites

The following packages are required on Ubuntu:

- GCC
- Apache2
- MySQL Server
- MySQL development libraries
- Git
- Make

Install them using:

```bash
sudo apt update

sudo apt install -y \
    build-essential \
    apache2 \
    mysql-server \
    default-libmysqlclient-dev \
    git \
    make \
    gdb \
    valgrind
```

Enable CGI support:

```bash
sudo a2enmod cgid
sudo systemctl restart apache2
```

## Installation and Setup

### 1. Clone the repository

```bash
git clone <YOUR_REPOSITORY_URL>
cd retail-store-oslab-project
```

### 2. Start the services

```bash
sudo systemctl enable --now apache2
sudo systemctl enable --now mysql
```

### 3. Create the database

Open MySQL:

```bash
sudo mysql
```

Create the database and application user:

```sql
CREATE DATABASE retail_store;

CREATE USER 'retail_user'@'localhost'
IDENTIFIED BY 'YOUR_PASSWORD';

GRANT ALL PRIVILEGES ON retail_store.*
TO 'retail_user'@'localhost';

FLUSH PRIVILEGES;
```

### 4. Create the products table

```sql
USE retail_store;

CREATE TABLE products (
    id INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    price DECIMAL(10,2) NOT NULL,
    stock INT NOT NULL DEFAULT 0
);
```

Insert sample data:

```sql
INSERT INTO products (name, price, stock)
VALUES
('Keyboard', 799.00, 20),
('Mouse', 399.00, 30),
('Monitor', 8999.00, 10);
```

### 5. Compile a CGI program

Example:

```bash
gcc src/products.c \
    -o cgi-bin/products.cgi \
    $(mysql_config --cflags --libs)
```

### 6. Deploy the CGI executable

```bash
sudo cp cgi-bin/products.cgi /usr/lib/cgi-bin/
sudo chmod 755 /usr/lib/cgi-bin/products.cgi
```

### 7. Access the application

Open the following URL in your browser:

```text
http://localhost/cgi-bin/products.cgi
```

If accessing the VM from another machine, replace `localhost` with the VM's IP address.

## Planned Application Features

The following features are planned for development:

- Admin authentication
- Product management
- Inventory management
- Shopping cart
- Order placement and management
- Basic sales reports

## Operating System Concepts

The project aims to demonstrate selected OS concepts through practical implementation:

- Process creation and management using `fork()` and `waitpid()`
- Inter-process communication using pipes and FIFOs
- Multithreading using POSIX threads
- Synchronization using mutexes and semaphores
- File handling and record locking
- Signal handling
- Logging and concurrent access management

## Development Status

**Current progress:**

- [x] Ubuntu development environment configured
- [x] Apache HTTP Server configured
- [x] Apache CGI execution tested with a C program
- [x] MySQL database and application user configured
- [x] Sample products table created
- [ ] C-to-MySQL product listing integration
- [ ] Admin functionality
- [ ] Cart and order management
- [ ] OS concept integration
- [ ] Testing and documentation

## Security Notes

- Never commit database passwords or other credentials.
- Keep sensitive configuration outside publicly accessible directories.
- Validate user input before processing database queries.
- Use parameterized SQL queries for user-supplied data.
- Escape dynamic content before generating HTML.

## Academic Project

**Course:** EGC 301P - Operating Systems Lab

**Project:** Online Retail Store Management System

**Platform:** Linux

**Backend:** C with Apache CGI

**Database:** MySQL
