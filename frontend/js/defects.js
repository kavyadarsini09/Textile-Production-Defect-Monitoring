/*
 * ============================================================
 *  defects.js
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Connects Defect Monitoring UI to GET/POST /api/defects
 *  and GET /api/production.
 * ============================================================
 */

(function () {
    "use strict";

    document.addEventListener("DOMContentLoaded", function () {
        const App = window.TextileApp;
        const Api = window.TextileApi;
        if (!App || !Api) return;

        const form = document.getElementById("defectForm");
        const alertEl = document.getElementById("defectAlert");
        const batchSelect = document.getElementById("defectBatchId");
        const searchInput = document.getElementById("defectSearch");
        const severityFilter = document.getElementById("defectSeverityFilter");
        const tableBody = document.getElementById("defectTableBody");
        const countEl = document.getElementById("defectRecordCount");
        const totalEl = document.getElementById("defectTotalMetres");

        let defects = [];
        let productions = [];

        function populateBatchOptions() {
            if (!batchSelect) return;
            const currentVal = batchSelect.value;
            batchSelect.innerHTML =
                '<option value="">Select Batch ID</option>' +
                productions
                    .map((p) => {
                        return (
                            '<option value="' + App.escapeHtml(p.batchId) + '">' +
                            App.escapeHtml(p.batchId + " — " + p.fabricType) +
                            "</option>"
                        );
                    })
                    .join("");
            if (currentVal) batchSelect.value = currentVal;
        }

        function renderTable() {
            const query = (searchInput ? searchInput.value : "").trim().toLowerCase();
            const sev = severityFilter ? severityFilter.value : "";

            const filtered = defects.filter((d) => {
                const matchesQuery =
                    !query ||
                    d.batchId.toLowerCase().includes(query) ||
                    d.defectId.toLowerCase().includes(query) ||
                    d.defectType.toLowerCase().includes(query);
                const matchesSev = !sev || d.severity === sev;
                return matchesQuery && matchesSev;
            });

            const totalDefective = defects.reduce(
                (sum, d) => sum + Number(d.defectiveMetres || 0),
                0
            );
            if (countEl) countEl.textContent = String(defects.length);
            if (totalEl) totalEl.textContent = App.formatMetres(totalDefective);

            if (!tableBody) return;
            if (!filtered.length) {
                tableBody.innerHTML =
                    '<tr><td colspan="6" class="empty-state">No defect records found.</td></tr>';
                return;
            }

            tableBody.innerHTML = filtered
                .map((d) => {
                    return (
                        "<tr>" +
                        "<td><strong>" + App.escapeHtml(d.defectId) + "</strong></td>" +
                        "<td>" + App.escapeHtml(d.batchId) + "</td>" +
                        "<td>" + App.escapeHtml(d.defectType) + "</td>" +
                        '<td class="text-right">' + App.formatMetres(d.defectiveMetres) + "</td>" +
                        '<td><span class="' + App.getSeverityBadgeClass(d.severity) + '">' +
                        App.escapeHtml(d.severity) + "</span></td>" +
                        "<td>" + App.escapeHtml(d.description) + "</td>" +
                        "</tr>"
                    );
                })
                .join("");
        }

        async function loadAll() {
            try {
                const [prodRes, defRes] = await Promise.all([
                    Api.getProduction(),
                    Api.getDefects()
                ]);
                productions = prodRes.records || [];
                defects = defRes.records || [];
                App.setConnectionStatus(true);
                populateBatchOptions();
                renderTable();
            } catch (err) {
                productions = [];
                defects = [];
                populateBatchOptions();
                renderTable();
                App.setConnectionStatus(false, err.message);
            }
        }

        if (form) {
            form.addEventListener("submit", async function (e) {
                e.preventDefault();
                App.clearAlert(alertEl);

                const defectId = document.getElementById("defectId").value.trim();
                const batchId = batchSelect ? batchSelect.value.trim() : "";
                const defectType = document.getElementById("defectType").value.trim();
                const metresRaw = document.getElementById("defectMetres").value.trim();
                const severity = document.getElementById("defectSeverity").value.trim();
                const description = document.getElementById("defectDescription").value.trim();

                if (!defectId || !batchId || !defectType || !metresRaw || !severity || !description) {
                    App.showAlert(alertEl, "All defect fields are required.", "error");
                    return;
                }

                const defectiveMetres = Number(metresRaw);
                if (!Number.isFinite(defectiveMetres) || defectiveMetres <= 0) {
                    App.showAlert(alertEl, "Defective metres must be greater than zero.", "error");
                    return;
                }

                try {
                    await Api.createDefect({
                        defectId,
                        batchId,
                        defectType,
                        defectiveMetres,
                        severity,
                        description
                    });
                    form.reset();
                    App.showAlert(
                        alertEl,
                        'Defect "' + defectId + '" saved to defects.csv.',
                        "success"
                    );
                    await loadAll();
                } catch (err) {
                    App.showAlert(alertEl, err.message, "error");
                }
            });
        }

        if (searchInput) searchInput.addEventListener("input", renderTable);
        if (severityFilter) severityFilter.addEventListener("change", renderTable);

        loadAll();
    });
})();
