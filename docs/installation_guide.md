# Installation and Deployment Guide

## 1. Requirements

This guide targets an Ubuntu Linux environment.

Required packages:

- GCC and build tools
- Apache HTTP Server
- MySQL Server
- MySQL development headers/client library
- `make`
- Git

Install the packages:

```bash
sudo apt update
sudo apt install build-essential apache2 mysql-server \
  default-libmysqlclient-dev git make
```

## 2. Obtain the source code

Clone the repository:

```bash
git clone https://github.com/ybsid41/retail-store-oslab-project.git
cd retail-store-oslab-project
```

If working from an existing checkout, pull the latest committed changes:

```bash
git pull
```

## 3. Start required services

```bash
sudo systemctl enable --now apache2
sudo systemctl enable --now mysql
```

Verify:

```bash
sudo systemctl status apache2 mysql --no-pager
```

## 4. Configure the database

Create the database and application account using MySQL administrative access. The following is an example; choose a strong local password and use the same value in the local configuration header.

```bash
sudo mysql
```

In the MySQL prompt:

```sql
CREATE DATABASE retail_store;
CREATE USER 'retail_user'@'localhost' IDENTIFIED BY 'REPLACE_WITH_A_STRONG_PASSWORD';
GRANT ALL PRIVILEGES ON retail_store.* TO 'retail_user'@'localhost';
FLUSH PRIVILEGES;
EXIT;
```

Configure the local file `cgi-bin/db_config.h` with the database host, database name, username, and password expected by the source code. This file is intentionally excluded from version control. Never commit it or publish its contents.

Load the schema:

```bash
mysql -u retail_user -p retail_store < database/schema.sql
```

If the schema file itself creates/selects the database, follow its contents and avoid creating the database twice.

## 5. Configure Apache CGI

Enable the CGI module:

```bash
sudo a2enmod cgid
```

The application uses these deployment locations:

- Static frontend files: `/var/www/html/`
- CGI executables: `/usr/lib/cgi-bin/`

Ubuntu's standard CGI configuration normally maps `/cgi-bin/` to `/usr/lib/cgi-bin/`. Confirm that the Apache configuration contains an appropriate `ScriptAlias` and permits CGI execution.

Restart Apache after configuration changes:

```bash
sudo systemctl restart apache2
```

## 6. Build the application

From the repository root:

```bash
make clean
make
make tests
```

The default build compiles the CGI applications and standalone OS demonstration programs. `make tests` builds the logging test programs.

## 7. Deploy frontend and CGI files

Copy the static files:

```bash
sudo cp public/* /var/www/html/
```

Copy the compiled CGI executables:

```bash
sudo cp cgi-bin/*.cgi /usr/lib/cgi-bin/
sudo chmod 755 /usr/lib/cgi-bin/*.cgi
```

Reload Apache:

```bash
sudo systemctl reload apache2
```

If a CGI executable is missing from `cgi-bin/`, build or configure that target before copying. Do not copy C source files as CGI executables.

## 8. Configure application logging

The logging utility writes to:

`/var/log/retail-store/store.log`

Create the directory and grant the Apache worker account access:

```bash
sudo mkdir -p /var/log/retail-store
sudo chown www-data:www-data /var/log/retail-store
sudo chmod 750 /var/log/retail-store
```

## 9. Verify the installation

1. Open the server's IP address in a browser.
2. Confirm that the product catalogue loads.
3. Test product administration.
4. Add a product to the cart and verify cart totals.
5. Clear the cart and verify it is empty.
6. Complete a test checkout and verify order history.
7. Check the Apache and application logs if an endpoint fails.

For the VM setup used during development, the URL was `http://192.168.64.2/`. Use the current VM IP if it changes.

## 10. Useful maintenance commands

```bash
# Rebuild everything
make clean && make && make tests

# Check services
sudo systemctl status apache2 mysql --no-pager

# Apache errors
sudo tail -n 50 /var/log/apache2/error.log

# Application events
sudo tail -n 50 /var/log/retail-store/store.log
```

## 11. Credential and deployment safety

- Keep `cgi-bin/db_config.h` local and out of Git.
- Do not expose the development VM or database directly to untrusted networks.
- The project is an academic demonstration and does not include production-grade authentication or real payment processing.
