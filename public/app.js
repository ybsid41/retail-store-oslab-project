
const productGrid = document.getElementById("product-grid");
const statusMessage = document.getElementById("status");

async function loadProducts() {
    try {
        const response = await fetch("/cgi-bin/products.cgi");

        if (!response.ok) {
            throw new Error("Server returned an error.");
        }

        const data = await response.json();

        if (data.error) {
            throw new Error(data.error);
        }

        productGrid.innerHTML = "";

        if (data.products.length === 0) {
            statusMessage.textContent = "No products available.";
            return;
        }

        data.products.forEach(product => {
            const card = document.createElement("div");
            card.className = "product-card";

            const name = document.createElement("h3");
            name.textContent = product.name;

            const price = document.createElement("p");
            price.className = "price";
            price.textContent = `₹${Number(product.price).toFixed(2)}`;

            const stock = document.createElement("p");
            stock.className = "stock";
            stock.textContent = `Available stock: ${product.stock}`;

            card.append(name, price, stock);
            productGrid.appendChild(card);
        });

        statusMessage.textContent = "";

    } catch (error) {
        statusMessage.textContent = "Unable to load products.";
        console.error("Product loading error:", error);
    }
}

loadProducts();
