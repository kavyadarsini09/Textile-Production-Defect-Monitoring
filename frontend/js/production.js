/*
 * ============================================================
 *  production.js
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Connects Production Management UI to GET/POST /api/production.
 * ============================================================
 */

(function () {
    "use strict";

    document.addEventListener("DOMContentLoaded", function () {
        const App = window.TextileApp;
        const Api = window.TextileApi;
        if (!App || !Api) return;

        const form = document.getElementById("productionForm");
        const alertEl = document.getElementById("productionAlert");
        const searchInput = document.getElementById("productionSearch");
        const tableBody = document.getElementById("productionTableBody");
        const countEl = document.getElementById("productionRecordCount");
        const totalEl = document.getElementById("productionTotalMetres");

        let records = [];

        function renderTable() {
            const query = (searchInput ? searchInput.value : "").trim().toLowerCase();
            const filtered = records.filter((p) => {
                if (!query) return true;
                return (
                    p.batchId.toLowerCase().includes(query) ||
                    p.fabricType.toLowerCase().includes(query) ||
                    p.machineId.toLowerCase().includes(query)
                );
            });

            const totalMetres = records.reduce(
                (sum, p) => sum + Number(p.quantityMetres || 0),
                0
            );
            if (countEl) countEl.textContent = String(records.length);
            if (totalEl) totalEl.textContent = App.formatMetres(totalMetres);

            if (!tableBody) return;
            if (!filtered.length) {
                tableBody.innerHTML =
                    '<tr><td colspan="5" class="empty-state">No production records found.</td></tr>';
                return;
            }

            tableBody.innerHTML = filtered
                .map((p) => {
                    return (
                        "<tr>" +
                        "<td><strong>" + App.escapeHtml(p.batchId) + "</strong></td>" +
                        "<td>" + App.escapeHtml(p.fabricType) + "</td>" +
                        "<td>" + App.escapeHtml(p.machineId) + "</td>" +
                        '<td class="text-right">' + App.formatMetres(p.quantityMetres) + "</td>" +
                        "<td>" + App.escapeHtml(p.productionDate) + "</td>" +
                        "</tr>"
                    );
                })
                .join("");
        }

        async function loadProduction() {
            try {
                const res = await Api.getProduction();
                records = res.records || [];
                App.setConnectionStatus(true);
                renderTable();
            } catch (err) {
                records = [];
                renderTable();
                App.setConnectionStatus(false, err.message);
            }
        }

        if (form) {
            form.addEventListener("submit", async function (e) {
                e.preventDefault();
                App.clearAlert(alertEl);

                const batchId = document.getElementById("prodBatchId").value.trim();
                const fabricType = document.getElementById("prodFabricType").value.trim();
                const machineId = document.getElementById("prodMachineId").value.trim();
                const qtyRaw = document.getElementById("prodQuantity").value.trim();
                const productionDate = document.getElementById("prodDate").value.trim();

                if (!batchId || !fabricType || !machineId || !qtyRaw || !productionDate) {
                    App.showAlert(alertEl, "All fields are required.", "error");
                    return;
                }

                const quantityMetres = Number(qtyRaw);
                if (!Number.isFinite(quantityMetres) || quantityMetres <= 0) {
                    App.showAlert(alertEl, "Quantity must be greater than zero.", "error");
                    return;
                }

                try {
                    await Api.createProduction({
                        batchId,
                        fabricType,
                        machineId,
                        quantityMetres,
                        productionDate
                    });
                    form.reset();
                    App.showAlert(
                        alertEl,
                        'Production batch "' + batchId + '" saved to production.csv.',
                        "success"
                    );
                    await loadProduction();
                } catch (err) {
                    App.showAlert(alertEl, err.message, "error");
                }
            });
        }

        if (searchInput) searchInput.addEventListener("input", renderTable);

        loadProduction();
    });
})();
