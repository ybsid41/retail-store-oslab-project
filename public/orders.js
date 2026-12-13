
const container = document.getElementById("orders-container");

async function loadOrders() {
    try {
        const response = await fetch("/cgi-bin/orders.cgi");
        const data = await response.json();

        container.replaceChildren();

        if (!data.success) {
            container.textContent = data.message || "Could not load orders.";
            return;
        }

        if (data.orders.length === 0) {
            container.textContent = "No orders have been placed yet.";
            return;
        }

        data.orders.forEach(order => {
            const card = document.createElement("section");
            card.className = "product-card";

            const heading = document.createElement("h3");
            heading.textContent = `Order #${order.id}`;

            const date = document.createElement("p");
            date.textContent = `Date: ${order.created_at}`;

            const status = document.createElement("p");
            status.textContent = `Status: ${order.status}`;

            const itemsHeading = document.createElement("h4");
            itemsHeading.textContent = "Items";

            const itemList = document.createElement("ul");

            order.items.forEach(item => {
                const li = document.createElement("li");
                li.textContent =
                    `${item.name} - ₹${Number(item.price).toFixed(2)} × ${item.quantity}`;
                itemList.appendChild(li);
            });

            const total = document.createElement("h4");
            total.textContent = `Total: ₹${Number(order.total).toFixed(2)}`;

            card.append(heading, date, status, itemsHeading, itemList, total);
            container.appendChild(card);
        });

    } catch (error) {
        console.error("Error loading orders:", error);
        container.textContent = "Unable to connect to the server.";
    }
}

loadOrders();
