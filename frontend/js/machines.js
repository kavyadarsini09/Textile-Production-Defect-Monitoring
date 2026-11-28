/*
 * ============================================================
 *  machines.js
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Connects Machine Management UI to GET/POST /api/machines.
 * ============================================================
 */

(function () {
    "use strict";

    document.addEventListener("DOMContentLoaded", function () {
        const App = window.TextileApp;
        const Api = window.TextileApi;
        if (!App || !Api) return;

        const addForm = document.getElementById("machineForm");
        const addAlert = document.getElementById("machineAlert");
        const searchInput = document.getElementById("machineSearch");
        const tableBody = document.getElementById("machineTableBody");

        const elTotal = document.getElementById("machTotal");
        const elRunning = document.getElementById("machRunning");
        const elMaint = document.getElementById("machMaintenance");
        const elHours = document.getElementById("machTotalHours");

        let machines = [];

        function renderMachines() {
            const runningCount = machines.filter((m) => m.status === "Running").length;
            const maintCount = machines.filter((m) => m.status === "Maintenance").length;
            const totalHours = machines.reduce(
                (sum, m) => sum + Number(m.operatingHours || 0),
                0
            );

            if (elTotal) elTotal.textContent = String(machines.length);
            if (elRunning) elRunning.textContent = String(runningCount);
            if (elMaint) elMaint.textContent = String(maintCount);
            if (elHours) elHours.textContent = App.formatNumber(totalHours, 1) + " hrs";

            const query = (searchInput ? searchInput.value : "").trim().toLowerCase();
            const filtered = machines.filter((m) => {
                if (!query) return true;
                return (
                    m.machineId.toLowerCase().includes(query) ||
                    m.machineType.toLowerCase().includes(query) ||
                    m.status.toLowerCase().includes(query)
                );
            });

            if (!tableBody) return;
            if (!filtered.length) {
                tableBody.innerHTML =
                    '<tr><td colspan="4" class="empty-state">No machine records found.</td></tr>';
                return;
            }

            tableBody.innerHTML = filtered
                .map((m) => {
                    return (
                        "<tr>" +
                        "<td><strong>" + App.escapeHtml(m.machineId) + "</strong></td>" +
                        "<td>" + App.escapeHtml(m.machineType) + "</td>" +
                        '<td><span class="' + App.getMachineBadgeClass(m.status) + '">' +
                        App.escapeHtml(m.status) + "</span></td>" +
                        '<td class="text-right">' + App.formatNumber(m.operatingHours, 1) + " hrs</td>" +
                        "</tr>"
                    );
                })
                .join("");
        }

        async function loadMachines() {
            try {
                const res = await Api.getMachines();
                machines = res.records || [];
                App.setConnectionStatus(true);
                renderMachines();
            } catch (err) {
                machines = [];
                renderMachines();
                App.setConnectionStatus(false, err.message);
            }
        }

        if (addForm) {
            addForm.addEventListener("submit", async function (e) {
                e.preventDefault();
                App.clearAlert(addAlert);

                const machineId = document.getElementById("machId").value.trim();
                const machineType = document.getElementById("machType").value.trim();
                const status = document.getElementById("machStatus").value.trim();
                const hoursRaw = document.getElementById("machHours").value.trim();

                if (!machineId || !machineType || !status || hoursRaw === "") {
                    App.showAlert(addAlert, "All machine fields are required.", "error");
                    return;
                }

                const operatingHours = Number(hoursRaw);
                if (!Number.isFinite(operatingHours) || operatingHours < 0) {
                    App.showAlert(addAlert, "Operating hours cannot be negative.", "error");
                    return;
                }

                try {
                    await Api.createMachine({
                        machineId,
                        machineType,
                        status,
                        operatingHours
                    });
                    addForm.reset();
                    App.showAlert(
                        addAlert,
                        'Machine "' + machineId + '" saved to machines.csv.',
                        "success"
                    );
                    await loadMachines();
                } catch (err) {
                    App.showAlert(addAlert, err.message, "error");
                }
            });
        }

        if (searchInput) searchInput.addEventListener("input", renderMachines);

        loadMachines();
    });
})();
