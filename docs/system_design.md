# System Design Document

## 1. Project overview

The Online Retail Store Management System is a web-based application implemented in C on Linux. Apache serves the frontend and executes C programs through the Common Gateway Interface (CGI). The CGI programs communicate with a MySQL database to retrieve products, maintain the shopping cart, and process orders.

The project also demonstrates operating-system concepts through separate C programs and selected integrations in the application.

## 2. Objectives

- Build a functional retail-store workflow using Linux systems programming.
- Use C CGI programs to connect a browser-based interface to MySQL.
- Support product browsing, administration, cart operations, checkout, and order history.
- Demonstrate process creation, multithreading, synchronization, signals, file locking, and logging.
- Apply database transactions and row locking to protect order processing.

## 3. High-level architecture

```text
+-----------------------------+
| Browser                     |
| HTML / CSS / JavaScript     |
+--------------+--------------+
               | HTTP requests
               v
+-----------------------------+
| Apache HTTP Server          |
| Static files + CGI          |
+--------------+--------------+
               | executes CGI programs
               v
+-----------------------------+
| C CGI application           |
| products, cart, checkout,   |
| orders, administration      |
+--------------+--------------+
               | MySQL client API
               v
+-----------------------------+
| MySQL database              |
| products, cart_items,       |
| orders, order_items         |
+-----------------------------+

Separate OS demonstrations:
process workers | pthread workers | mutex | signals
file logging with fcntl record locking
```

## 4. Major application components

### Frontend

The `public/` directory contains the browser interface:

- `index.html`, `app.js`: product catalogue.
- `admin.html`, `admin.js`: product administration.
- `cart.html`, `cart.js`: cart display and cart actions.
- `checkout.html`, `checkout.js`: checkout interaction.
- `orders.html`, `orders.js`: order history.
- `style.css`: shared styling.

The JavaScript sends HTTP requests to CGI endpoints and renders the returned JSON data.

### CGI backend

The `cgi-bin/` directory contains C programs compiled as CGI executables. The main application endpoints are:

| Program | Responsibility |
|---|---|
| `products.c` | Retrieve products for the catalogue |
| `add_product.c` | Add a product |
| `update_product.c` | Update a product |
| `delete_product.c` | Delete a product |
| `cart.c` | Retrieve cart contents and totals |
| `add_to_cart.c` | Add a product to the shared cart |
| `clear_cart.c` | Clear the shared cart |
| `checkout.c` | Validate stock and create an order |
| `orders.c` | Retrieve order history |

The administrative interface is implemented through the dedicated product-management CGI programs (`add_product.c`, `update_product.c`, and `delete_product.c`). The exact deployed CGI endpoint names are the corresponding `.cgi` binaries in `/usr/lib/cgi-bin/`.

### Database

The application uses the `retail_store` database. The principal tables are:

| Table | Purpose |
|---|---|
| `products` | Product name, price, and available stock |
| `cart_items` | Product and quantity in the shared cart |
| `orders` | Order total, status, and creation timestamp |
| `order_items` | Items belonging to an order, including name and price snapshots |

`order_items` stores product-name and price snapshots so the order history can retain the details recorded at purchase time.

## 5. Checkout and data consistency

Checkout uses a database transaction. Its main sequence is:

1. Start a transaction.
2. Read cart items and corresponding product stock while locking the relevant product rows.
3. Validate requested quantities against available stock.
4. Insert the order.
5. Insert the order-item records.
6. Reduce product stock.
7. Clear the cart.
8. Commit the transaction.

If a step fails, the operation rolls back rather than leaving a partially created order. The payment step is simulated and does not contact a payment provider.

## 6. Operating-system concepts demonstrated

### File handling and synchronization

The logging utility in `logger.h` opens the application log in append mode and uses `fcntl()` write locking to serialize concurrent log writes. It writes timestamped records containing process information and the event.

Log location used by the deployed application:

`/var/log/retail-store/store.log`

### Process management

`order_worker.c` demonstrates process creation using `fork()` and waiting for child processes. Each child establishes its own MySQL connection. Workers claim pending orders using database row locking with `FOR UPDATE SKIP LOCKED`, update their status, and complete the simulated processing task.

### Multithreading

`thread_worker.c` demonstrates creation and joining of pthreads. `mutex_demo.c` demonstrates a shared counter race condition and protects the critical section using a pthread mutex.

`thread_order_worker.c` demonstrates concurrent order processing using multiple threads. Each worker uses its own MySQL connection and MySQL thread initialization. A mutex protects the shared completed-order counter. Order claiming uses transactional row locking to avoid workers claiming the same pending order.

### Signals

`signal_demo.c` demonstrates signal handling with `sigaction()`. The handler sets a `volatile sig_atomic_t` flag; the main execution flow checks the flag and performs shutdown outside the handler. The threaded order worker also supports graceful shutdown by allowing already-claimed work to finish before its threads exit.

## 7. Error handling and security considerations

- CGI endpoints validate HTTP request methods where applicable.
- Database operations use MySQL APIs; prepared statements are used for parameterized operations.
- Input parsing is validated for important numeric fields.
- JSON strings are escaped before being returned to the browser.
- Database credentials are kept in `cgi-bin/db_config.h`, which must remain excluded from version control.
- The application is a lab project, not a production-hardened commerce platform.

## 8. Known limitations and future improvements

- The cart is shared rather than associated with individual users.
- Customer registration, login, sessions, and role-based authorization are not implemented.
- Payment is simulated.
- Production deployment would require HTTPS, stronger authentication and authorization, CSRF protection, rate limiting, secure secret management, monitoring, and more comprehensive automated tests.
- Worker recovery for orders left in `PROCESSING` after an unexpected crash could be improved.
