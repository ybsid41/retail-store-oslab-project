
CC = gcc
CFLAGS = -Wall -Wextra -O2
MYSQL_CONFIG = mysql_config
MYSQL_CFLAGS = $(shell $(MYSQL_CONFIG) --cflags)
MYSQL_LIBS = $(shell $(MYSQL_CONFIG) --libs)

# CGI applications
CGI_PROGRAMS = products cart orders add_to_cart clear_cart checkout \
               add_product update_product delete_product

CGI_BINARIES = $(addprefix cgi-bin/,$(addsuffix .cgi,$(CGI_PROGRAMS)))

# Standalone OS demonstrations
OS_PROGRAMS = order_worker thread_worker mutex_demo signal_demo \
              thread_order_worker

# Test programs
TEST_PROGRAMS = test_logger test_concurrent

.PHONY: all cgi os tests clean help

all: cgi os

cgi: $(CGI_BINARIES)

os: $(OS_PROGRAMS)

tests: $(TEST_PROGRAMS)

# Compile CGI programs with MySQL
cgi-bin/%.cgi: cgi-bin/%.c
	$(CC) $(CFLAGS) $(MYSQL_CFLAGS) $< -o $@ $(MYSQL_LIBS)

# Process-based MySQL worker
order_worker: cgi-bin/order_worker.c
	$(CC) $(CFLAGS) $(MYSQL_CFLAGS) $< -o $@ $(MYSQL_LIBS)

# Multithreaded MySQL worker
thread_order_worker: cgi-bin/thread_order_worker.c
	$(CC) $(CFLAGS) -pthread $(MYSQL_CFLAGS) $< -o $@ $(MYSQL_LIBS)

# Standalone pthread programs
thread_worker: cgi-bin/thread_worker.c
	$(CC) $(CFLAGS) -pthread $< -o $@

mutex_demo: cgi-bin/mutex_demo.c
	$(CC) $(CFLAGS) -pthread $< -o $@

# Signal handling demonstration
signal_demo: cgi-bin/signal_demo.c
	$(CC) $(CFLAGS) $< -o $@

# Test programs
test_logger: cgi-bin/test_logger.c
	$(CC) $(CFLAGS) $< -o $@

test_concurrent: cgi-bin/test_concurrent.c
	$(CC) $(CFLAGS) $< -o $@

# Remove generated binaries
clean:
	rm -f $(CGI_BINARIES) $(OS_PROGRAMS) $(TEST_PROGRAMS)

help:
	@echo "Available targets:"
	@echo "  make        - Build CGI and OS programs"
	@echo "  make cgi    - Build CGI applications"
	@echo "  make os     - Build OS demonstrations"
	@echo "  make tests  - Build test programs"
	@echo "  make clean  - Remove generated binaries"
	@echo "  make help   - Show this help"