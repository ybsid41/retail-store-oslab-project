# User Manual

## 1. Accessing the application

1. Ensure the Linux VM is running.
2. Ensure Apache and MySQL are running.
3. Open the application URL in a browser. In the lab setup described for this project, the URL is:

   `http://192.168.64.2/`

   The address may differ if the VM network configuration changes.

## 2. Browsing products

1. Open the homepage.
2. Browse the available products.
3. Review each product's displayed price and stock availability.

The catalogue is retrieved from the MySQL `products` table.

## 3. Managing products (administrator)

Open the **Admin** page.

- **Add:** Enter the product details and submit the form.
- **Update:** Select or identify an existing product, edit its details, and submit the update.
- **Delete:** Select or identify the product and confirm deletion.

Use valid prices and non-negative stock values. Product changes are stored in the database.

## 4. Shopping cart

1. From the catalogue, add a product to the cart.
2. Open the **Cart** page.
3. Review product names, quantities, prices, subtotals, and the cart total.
4. Use the available cart controls to change quantities if supported by the interface.
5. Use **Clear Cart** to remove all items from the shared cart.

**Important:** The current implementation has one shared cart. It is not a separate cart for each customer or browser.

## 5. Checkout

1. Review the cart before checkout.
2. Open the **Checkout** page.
3. Submit the checkout action.
4. The backend validates stock and creates the order within a database transaction.
5. On successful checkout, stock is reduced and the cart is cleared.

The payment process is simulated. No real payment is collected.

If checkout fails because stock is insufficient, review the cart and try again after adjusting the quantities.

## 6. Viewing order history

Open the **Orders** page to view recorded orders, including order status, date, total, and item details.

Order processing demonstrations may update order statuses through the worker programs.

## 7. Troubleshooting

| Problem | Checks |
|---|---|
| Website does not open | Confirm the VM is running and use its current IP address |
| Page loads but products do not appear | Check MySQL status, CGI deployment, and Apache error logs |
| CGI returns a server error | Check executable permissions, CGI configuration, and Apache error logs |
| Database connection fails | Check MySQL status and the local `db_config.h` configuration |
| Checkout fails | Check product stock and inspect the database/application logs |

Useful commands:

```bash
sudo systemctl status apache2 mysql --no-pager
sudo tail -n 50 /var/log/apache2/error.log
sudo tail -n 50 /var/log/retail-store/store.log
```

Do not share or commit database passwords.
