/*
 * ============================================================
 *  analytics.js
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Connects Production Analytics UI to GET /api/analytics and
 *  GET /api/defects.
 * ============================================================
 */

(function () {
    "use strict";

    document.addEventListener("DOMContentLoaded", async function () {
        const App = window.TextileApp;
        const Api = window.TextileApi;
        if (!App || !Api) return;

        const elDefectPct = document.getElementById("anaDefectPct");
        const elEfficiency = document.getElementById("anaEfficiency");
        const elCommon = document.getElementById("anaCommonDefect");
        const elCommonSub = document.getElementById("anaCommonSub");
        const elWorst = document.getElementById("anaWorstBatch");
        const elWorstSub = document.getElementById("anaWorstSub");
        const tableBody = document.getElementById("analyticsTableBody");

        try {
            const [s, defectsRes] = await Promise.all([
                Api.getAnalytics(),
                Api.getDefects()
            ]);
            App.setConnectionStatus(true);

            const batches = s.batches || [];
            const defects = defectsRes.records || [];

            if (elDefectPct) elDefectPct.textContent = App.formatPercent(s.overallDefectPercent);
            if (elEfficiency) elEfficiency.textContent = App.formatPercent(s.productionEfficiency);
            if (elCommon) elCommon.textContent = s.mostCommonDefect || "None";
            if (elCommonSub) elCommonSub.textContent = (s.mostCommonCount || 0) + " defect record(s)";
            if (elWorst) elWorst.textContent = s.worstBatchId || "N/A";
            if (elWorstSub) elWorstSub.textContent = "Defect rate: " + App.formatPercent(s.worstBatchPercent);

            if (tableBody) {
                tableBody.innerHTML = batches.length
                    ? batches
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
                          .join("")
                    : '<tr><td colspan="7" class="empty-state">No production data available.</td></tr>';
            }

            const typeCounts = {};
            defects.forEach((d) => {
                typeCounts[d.defectType] = (typeCounts[d.defectType] || 0) + 1;
            });
            const entries = Object.entries(typeCounts).map(([label, value]) => ({ label, value }));
            const palette = ["#0f2544", "#285591", "#3b82f6", "#f59e0b", "#dc2626"];

            function renderCharts() {
                const prodCanvas = document.getElementById("analyticsProdChart");
                if (prodCanvas) {
                    App.drawGroupedBarChart(
                        prodCanvas,
                        batches.map((b) => b.batchId),
                        batches.map((b) => b.productionQty),
                        batches.map((b) => b.acceptedQty),
                        "#0f2544",
                        "#2563eb"
                    );
                }

                const typeCanvas = document.getElementById("analyticsDefectTypeChart");
                const typeLegend = document.getElementById("analyticsDefectLegend");
                if (typeCanvas) App.drawDoughnutChart(typeCanvas, entries, palette);
                if (typeLegend) {
                    typeLegend.innerHTML = entries
                        .map((entry, idx) => {
                            return (
                                '<span class="legend-item">' +
                                '<span class="legend-swatch" style="background:' + palette[idx % palette.length] + '"></span>' +
                                App.escapeHtml(entry.label) + " (" + entry.value + ")" +
                                "</span>"
                            );
                        })
                        .join("");
                }

                const pctCanvas = document.getElementById("analyticsDefectRateChart");
                if (pctCanvas) {
                    App.drawSingleBarChart(
                        pctCanvas,
                        batches.map((b) => b.batchId),
                        batches.map((b) => b.defectPercent),
                        function (val) {
                            if (val <= App.THRESHOLDS.EXCELLENT) return "#16a34a";
                            if (val <= App.THRESHOLDS.GOOD) return "#2563eb";
                            if (val <= App.THRESHOLDS.NEEDS_IMPROVEMENT) return "#d97706";
                            return "#dc2626";
                        }
                    );
                }
            }

            renderCharts();
            window.addEventListener("resize", renderCharts);
        } catch (err) {
            if (tableBody) {
                tableBody.innerHTML =
                    '<tr><td colspan="7" class="empty-state">Unable to load analytics from C++ backend.</td></tr>';
            }
            App.setConnectionStatus(false, err.message);
        }
    });
})();
