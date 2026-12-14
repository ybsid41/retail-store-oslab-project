# Online Retail Store Management System

A C-based online retail store management system built on Linux using Apache CGI and MySQL. The project combines a small web application with Linux systems-programming demonstrations.

## Documentation

- [System Design](docs/system_design.md): architecture, components, database design, and OS concepts.
- [Installation Guide](docs/installation_guide.md): dependencies, database setup, compilation, Apache deployment, and verification.
- [User Manual](docs/user_manual.md): instructions for customers and administrators.
- [Presentation](docs/OS_Project_Presentation.pptx): PPT showcasing usages of OS concepts

## Main features

- Product catalogue backed by MySQL.
- Administrative product management: add, update, and delete products.
- Shared shopping cart with quantity and subtotal display.
- Checkout using a MySQL transaction, stock validation, and stock reduction.
- Order history.
- File-based event logging protected by `fcntl()` record locking.
- Process-based and pthread-based order workers.
- Mutex demonstration, signal handling, and graceful worker shutdown.

## Technology

C, Linux, GCC, Apache HTTP Server, CGI, MySQL, HTML, CSS, JavaScript, POSIX processes, pthreads, signals, file locking, and MySQL transactions.

## Important limitations

This is an academic demonstration system. It currently uses a shared cart and does not implement customer accounts, authentication, or a real payment gateway. Payment is simulated. Do not expose it to the public internet or use it for real transactions without adding appropriate security and operational controls.
