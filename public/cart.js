
const cartItems = document.getElementById("cart-items");
const cartTotal = document.getElementById("cart-total");
const cartStatus = document.getElementById("cart-status");

async function loadCart() {
    try {
        const response = await fetch("/cgi-bin/cart.cgi");

        if (!response.ok) {
            throw new Error("Could not load cart.");
        }

        const data = await response.json();

        if (!data.success) {
            throw new Error(data.error || "Cart loading failed.");
        }

        cartItems.replaceChildren();

        if (data.items.length === 0) {
            cartStatus.textContent = "Your cart is empty.";
        } else {
            cartStatus.textContent = "";

            data.items.forEach(item => {
                const row = document.createElement("div");
                row.className = "cart-item";

                const details = document.createElement("p");
                details.textContent =
                    `${item.name} | ₹${item.price} × ${item.quantity}`;

                const subtotal = document.createElement("p");
                subtotal.textContent = `Subtotal: ₹${item.subtotal}`;

                row.append(details, subtotal);
                cartItems.appendChild(row);
            });
        }

        cartTotal.textContent = `Total: ₹${Number(data.total).toFixed(2)}`;

    } catch (error) {
        cartStatus.textContent = error.message;
    }
}

loadCart();
