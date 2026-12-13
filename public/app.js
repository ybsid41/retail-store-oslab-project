
const productGrid = document.getElementById("product-grid");
const statusMessage = document.getElementById("status");

async function loadProducts() {
    try {
        const response = await fetch("/cgi-bin/products.cgi");

        if (!response.ok) {
            throw new Error("Could not load products.");
        }

        const data = await response.json();

        productGrid.replaceChildren();

        data.products.forEach(product => {
            const card = document.createElement("div");
            card.className = "product-card";

            const name = document.createElement("h3");
            name.textContent = product.name;

            const price = document.createElement("p");
            price.textContent = `Price: ₹${product.price}`;

            const stock = document.createElement("p");
            stock.textContent = `Available: ${product.stock}`;

            const button = document.createElement("button");
            button.textContent = "Add to Cart";
            button.disabled = Number(product.stock) <= 0;

            button.addEventListener("click", () => {
                addToCart(product.id, button);
            });

            card.append(name, price, stock, button);
            productGrid.appendChild(card);
        });

        statusMessage.textContent = "";

    } catch (error) {
        statusMessage.textContent = error.message;
        console.error(error);
    }
}

async function addToCart(id, button) {
    button.disabled = true;
    button.textContent = "Adding...";

    try {
        const body = new URLSearchParams({
            product_id: id,
            quantity: 1
        });

        const response = await fetch("/cgi-bin/add_to_cart.cgi", {
            method: "POST",
            headers: {
                "Content-Type": "application/x-www-form-urlencoded"
            },
            body: body.toString()
        });

        const data = await response.json();

        if (!response.ok || !data.success) {
            throw new Error(data.error || "Could not add product.");
        }

        button.textContent = "Added!";
        statusMessage.textContent = data.message;

        setTimeout(() => {
            button.textContent = "Add to Cart";
            button.disabled = false;
        }, 1000);

    } catch (error) {
        statusMessage.textContent = error.message;
        button.textContent = "Add to Cart";
        button.disabled = false;
    }
}

loadProducts();
