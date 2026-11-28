/*
 * ============================================================
 *  quality.js
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Connects Quality Analysis UI to GET /api/analytics.
 * ============================================================
 */

(function () {
    "use strict";

    document.addEventListener("DOMContentLoaded", function () {
        const App = window.TextileApp;
        const Api = window.TextileApi;
        if (!App || !Api) return;

        const batchSearch = document.getElementById("qualityBatchSearch");
        const statusFilter = document.getElementById("qualityStatusFilter");
        const tableBody = document.getElementById("qualityTableBody");

        const elProduced = document.getElementById("qualTotalProduced");
        const elAccepted = document.getElementById("qualTotalAccepted");
        const elDefectPct = document.getElementById("qualOverallPercent");
        const elStatus = document.getElementById("qualOverallStatus");

        let batches = [];

        function renderQuality() {
            const query = (batchSearch ? batchSearch.value : "").trim().toLowerCase();
            const statusVal = statusFilter ? statusFilter.value : "";

            const filtered = batches.filter((b) => {
                const matchBatch =
                    !query ||
                    b.batchId.toLowerCase().includes(query) ||
                    b.fabricType.toLowerCase().includes(query);
                const matchStatus = !statusVal || b.qualityStatus === statusVal;
                return matchBatch && matchStatus;
            });

            if (!tableBody) return;
            if (!filtered.length) {
                tableBody.innerHTML =
                    '<tr><td colspan="7" class="empty-state">No quality records available.</td></tr>';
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
                        '<td class="text-right">' + App.formatMetres(b.acceptedQty) + "</td>" +
                        '<td class="text-right">' + App.formatPercent(b.defectPercent) + "</td>" +
                        '<td><span class="' + App.getQualityBadgeClass(b.qualityStatus) + '">' +
                        App.escapeHtml(b.qualityStatus) + "</span></td>" +
                        "</tr>"
                    );
                })
                .join("");
        }

        async function loadQuality() {
            try {
                const summary = await Api.getAnalytics();
                App.setConnectionStatus(true);

                batches = summary.batches || [];
                if (elProduced) elProduced.textContent = App.formatMetres(summary.totalProductionQty);
                if (elAccepted) elAccepted.textContent = App.formatMetres(summary.totalAcceptedQty);
                if (elDefectPct) elDefectPct.textContent = App.formatPercent(summary.overallDefectPercent);
                if (elStatus) {
                    elStatus.innerHTML =
                        '<span class="' +
                        App.getQualityBadgeClass(summary.qualityStatus) +
                        '">' +
                        App.escapeHtml(summary.qualityStatus || "-") +
                        "</span>";
                }
                renderQuality();
            } catch (err) {
                batches = [];
                renderQuality();
                App.setConnectionStatus(false, err.message);
            }
        }

        if (batchSearch) batchSearch.addEventListener("input", renderQuality);
        if (statusFilter) statusFilter.addEventListener("change", renderQuality);

        loadQuality();
    });
})();
