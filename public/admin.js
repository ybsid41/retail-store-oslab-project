
const form = document.getElementById("product-form");
const productId = document.getElementById("product-id");
const productName = document.getElementById("name");
const productPrice = document.getElementById("price");
const productStock = document.getElementById("stock");

const submitButton = document.getElementById("submit-button");
const cancelButton = document.getElementById("cancel-button");
const statusMessage = document.getElementById("form-status");
const inventoryBody = document.getElementById("inventory-body");

let products = [];

function showStatus(message, isError = false) {
    statusMessage.textContent = message;
    statusMessage.style.color = isError ? "red" : "green";
}

function resetForm() {
    form.reset();
    productId.value = "";
    submitButton.textContent = "Add Product";
    cancelButton.hidden = true;
}

async function loadProducts() {
    try {
        const response = await fetch("/cgi-bin/products.cgi");
        const data = await response.json();

        if (!response.ok || data.error) {
            throw new Error(data.error || "Could not load products.");
        }

        products = data.products;
        renderProducts();

    } catch (error) {
        inventoryBody.textContent = "";
        const row = document.createElement("tr");
        const cell = document.createElement("td");

        cell.colSpan = 5;
        cell.textContent = "Unable to load inventory.";

        row.appendChild(cell);
        inventoryBody.appendChild(row);

        showStatus(error.message, true);
    }
}

function renderProducts() {
    inventoryBody.textContent = "";

    if (products.length === 0) {
        const row = document.createElement("tr");
        const cell = document.createElement("td");

        cell.colSpan = 5;
        cell.textContent = "No products found.";

        row.appendChild(cell);
        inventoryBody.appendChild(row);
        return;
    }

    products.forEach(product => {
        const row = document.createElement("tr");

        const idCell = document.createElement("td");
        idCell.textContent = product.id;

        const nameCell = document.createElement("td");
        nameCell.textContent = product.name;

        const priceCell = document.createElement("td");
        priceCell.textContent = `₹${Number(product.price).toFixed(2)}`;

        const stockCell = document.createElement("td");
        stockCell.textContent = product.stock;

        const actionsCell = document.createElement("td");

        const editButton = document.createElement("button");
        editButton.textContent = "Edit";
        editButton.className = "edit-button";
        editButton.addEventListener("click", () => editProduct(product));

        const deleteButton = document.createElement("button");
        deleteButton.textContent = "Delete";
        deleteButton.className = "delete-button";
        deleteButton.addEventListener("click", () => deleteProduct(product));

        actionsCell.append(editButton, deleteButton);

        row.append(
            idCell,
            nameCell,
            priceCell,
            stockCell,
            actionsCell
        );

        inventoryBody.appendChild(row);
    });
}

function editProduct(product) {
    productId.value = product.id;
    productName.value = product.name;
    productPrice.value = product.price;
    productStock.value = product.stock;

    submitButton.textContent = "Save Changes";
    cancelButton.hidden = false;

    showStatus(`Editing product: ${product.name}`);

    form.scrollIntoView({ behavior: "smooth" });
}

cancelButton.addEventListener("click", () => {
    resetForm();
    showStatus("Editing cancelled.");
});

form.addEventListener("submit", async function (event) {
    event.preventDefault();

    const isEditing = productId.value !== "";

    const endpoint = isEditing
        ? "/cgi-bin/update_product.cgi"
        : "/cgi-bin/add_product.cgi";

    const body = new URLSearchParams(new FormData(form));

    submitButton.disabled = true;
    showStatus(isEditing ? "Updating product..." : "Adding product...");

    try {
        const response = await fetch(endpoint, {
            method: "POST",
            headers: {
                "Content-Type": "application/x-www-form-urlencoded"
            },
            body: body.toString()
        });

        const data = await response.json();

        if (!response.ok || !data.success) {
            throw new Error(data.error || "Operation failed.");
        }

        showStatus(data.message);
        resetForm();

        await loadProducts();

    } catch (error) {
        showStatus(error.message, true);
    } finally {
        submitButton.disabled = false;
    }
});

async function deleteProduct(product) {
    const confirmed = confirm(
        `Are you sure you want to delete "${product.name}"?`
    );

    if (!confirmed) return;

    try {
        const body = new URLSearchParams({
            id: product.id
        });

        const response = await fetch("/cgi-bin/delete_product.cgi", {
            method: "POST",
            headers: {
                "Content-Type": "application/x-www-form-urlencoded"
            },
            body: body.toString()
        });

        const data = await response.json();

        if (!response.ok || !data.success) {
            throw new Error(data.error || "Could not delete product.");
        }

        if (productId.value === String(product.id)) {
            resetForm();
        }

        showStatus(data.message);
        await loadProducts();

    } catch (error) {
        showStatus(error.message, true);
    }
}

loadProducts();
