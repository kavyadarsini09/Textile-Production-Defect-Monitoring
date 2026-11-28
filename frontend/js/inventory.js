/*
 * ============================================================
 *  inventory.js
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Connects Inventory Management UI to GET /api/inventory.
 * ============================================================
 */

(function () {
    "use strict";

    document.addEventListener("DOMContentLoaded", function () {
        const App = window.TextileApp;
        const Api = window.TextileApi;
        if (!App || !Api) return;

        const searchInput = document.getElementById("inventorySearch");
        const tableBody = document.getElementById("inventoryTableBody");

        const elProd = document.getElementById("invTotalProduction");
        const elDef = document.getElementById("invTotalDefective");
        const elAcc = document.getElementById("invTotalAccepted");
        const elRej = document.getElementById("invTotalRejected");
        const elAccRate = document.getElementById("invAcceptanceRate");
        const elRejRate = document.getElementById("invRejectionRate");
        const elBar = document.getElementById("invAcceptanceBar");

        let batches = [];

        function renderTable() {
            const query = (searchInput ? searchInput.value : "").trim().toLowerCase();
            const filtered = batches.filter((b) => {
                if (!query) return true;
                return (
                    b.batchId.toLowerCase().includes(query) ||
                    b.fabricType.toLowerCase().includes(query)
                );
            });

            if (!tableBody) return;
            if (!filtered.length) {
                tableBody.innerHTML =
                    '<tr><td colspan="6" class="empty-state">No inventory records available.</td></tr>';
                return;
            }

            tableBody.innerHTML = filtered
                .map((b) => {
                    return (
                        "<tr>" +
                        "<td><strong>" + App.escapeHtml(b.batchId) + "</strong></td>" +
                        "<td>" + App.escapeHtml(b.fabricType) + "</td>" +
                        '<td class="text-right">' + App.formatMetres(b.productionQty) + "</td>" +
                        '<td class="text-right">' + App.formatMetres(b.defectiveQty) + "</td>" +
                        '<td class="text-right"><strong>' + App.formatMetres(b.acceptedQty) + "</strong></td>" +
                        '<td class="text-right">' + App.formatMetres(b.rejectedQty) + "</td>" +
                        "</tr>"
                    );
                })
                .join("");
        }

        async function loadInventory() {
            try {
                const inv = await Api.getInventory();
                App.setConnectionStatus(true);

                const totalProd = Number(inv.totalProduction || 0);
                const totalDef = Number(inv.totalDefective || 0);
                const totalAcc = Number(inv.totalAccepted || 0);
                const totalRej = Number(inv.totalRejected || 0);
                batches = inv.batches || [];

                if (elProd) elProd.textContent = App.formatMetres(totalProd);
                if (elDef) elDef.textContent = App.formatMetres(totalDef);
                if (elAcc) elAcc.textContent = App.formatMetres(totalAcc);
                if (elRej) elRej.textContent = App.formatMetres(totalRej);

                const acceptRate = totalProd > 0 ? (totalAcc / totalProd) * 100 : 0;
                const rejectRate = totalProd > 0 ? (totalRej / totalProd) * 100 : 0;

                if (elAccRate) elAccRate.textContent = App.formatPercent(acceptRate);
                if (elRejRate) elRejRate.textContent = App.formatPercent(rejectRate);
                if (elBar) elBar.style.width = acceptRate.toFixed(1) + "%";

                renderTable();
            } catch (err) {
                batches = [];
                renderTable();
                App.setConnectionStatus(false, err.message);
            }
        }

        if (searchInput) searchInput.addEventListener("input", renderTable);

        loadInventory();
    });
})();
