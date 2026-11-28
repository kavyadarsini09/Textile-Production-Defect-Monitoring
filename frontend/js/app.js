/*
 * ============================================================
 *  app.js
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  Shared UI utilities, badge/formatting helpers, Canvas chart
 *  renderers, sidebar toggle, and live Dashboard initializer
 *  backed by the C++17 Crow REST API.
 * ============================================================
 */

(function (global) {
    "use strict";

    const THRESHOLDS = {
        EXCELLENT: 2.0,
        GOOD: 5.0,
        NEEDS_IMPROVEMENT: 10.0
    };

    function escapeHtml(value) {
        return String(value ?? "")
            .replace(/&/g, "&amp;")
            .replace(/</g, "&lt;")
            .replace(/>/g, "&gt;")
            .replace(/"/g, "&quot;")
            .replace(/'/g, "&#39;");
    }

    function formatNumber(num, decimals) {
        const val = Number(num) || 0;
        return val.toLocaleString(undefined, {
            minimumFractionDigits: decimals,
            maximumFractionDigits: decimals
        });
    }

    function formatMetres(num) {
        return formatNumber(num, 2) + " m";
    }

    function formatPercent(num) {
        return formatNumber(num, 2) + " %";
    }

    function showAlert(el, message, type) {
        if (!el) return;
        el.textContent = message;
        el.className = "alert show " + (type === "success" ? "alert-success" : "alert-error");
    }

    function clearAlert(el) {
        if (!el) return;
        el.textContent = "";
        el.className = "alert";
    }

    function getQualityBadgeClass(status) {
        if (status === "Excellent") return "badge badge-excellent";
        if (status === "Good") return "badge badge-good";
        if (status === "Needs Improvement") return "badge badge-warning";
        return "badge badge-danger";
    }

    function getSeverityBadgeClass(severity) {
        if (severity === "Low") return "badge badge-low";
        if (severity === "Medium") return "badge badge-medium";
        return "badge badge-high";
    }

    function getMachineBadgeClass(status) {
        if (status === "Running") return "badge badge-running";
        if (status === "Idle") return "badge badge-idle";
        return "badge badge-maintenance";
    }

    function setConnectionStatus(connected, message) {
        const pill = document.getElementById("apiStatusPill");
        if (pill) {
            pill.innerHTML =
                '<i class="demo-dot" style="background:' +
                (connected ? "#16a34a" : "#dc2626") +
                '"></i><span>' +
                escapeHtml(connected ? "C++ API Connected" : "Backend Offline") +
                "</span>";
        }
        const banner = document.getElementById("apiErrorBanner");
        if (banner) {
            if (!connected && message) {
                banner.textContent = message;
                banner.className = "alert alert-error show";
            } else {
                banner.textContent = "";
                banner.className = "alert";
            }
        }
    }

    // ── Canvas Charts ─────────────────────────────────────────
    function prepareCanvas(canvas) {
        if (!canvas) return null;
        const rect = canvas.parentElement.getBoundingClientRect();
        const dpr = window.devicePixelRatio || 1;
        const width = Math.max(280, Math.floor(rect.width));
        const height = Math.max(220, Math.floor(rect.height));
        canvas.width = width * dpr;
        canvas.height = height * dpr;
        const ctx = canvas.getContext("2d");
        ctx.scale(dpr, dpr);
        ctx.clearRect(0, 0, width, height);
        return { ctx, width, height };
    }

    function drawGroupedBarChart(canvas, labels, seriesA, seriesB, colorA, colorB) {
        const info = prepareCanvas(canvas);
        if (!info) return;
        const { ctx, width, height } = info;

        if (!labels.length) {
            ctx.fillStyle = "#64748b";
            ctx.font = "14px sans-serif";
            ctx.textAlign = "center";
            ctx.fillText("No data available", width / 2, height / 2);
            return;
        }

        const pad = { top: 20, right: 18, bottom: 38, left: 54 };
        const plotW = width - pad.left - pad.right;
        const plotH = height - pad.top - pad.bottom;
        const maxVal = Math.max(10, ...seriesA, ...seriesB) * 1.15;

        ctx.strokeStyle = "#e2e8f0";
        ctx.fillStyle = "#64748b";
        ctx.font = "11px sans-serif";
        ctx.textAlign = "right";
        for (let i = 0; i <= 4; i++) {
            const val = (maxVal / 4) * i;
            const y = pad.top + plotH - (val / maxVal) * plotH;
            ctx.beginPath();
            ctx.moveTo(pad.left, y);
            ctx.lineTo(pad.left + plotW, y);
            ctx.stroke();
            ctx.fillText(Math.round(val).toString(), pad.left - 8, y + 4);
        }

        const groupW = plotW / labels.length;
        const barW = Math.min(26, Math.max(10, groupW * 0.28));

        labels.forEach((label, idx) => {
            const centerX = pad.left + groupW * idx + groupW / 2;
            const hA = (seriesA[idx] / maxVal) * plotH;
            ctx.fillStyle = colorA;
            ctx.fillRect(centerX - barW - 2, pad.top + plotH - hA, barW, hA);

            const hB = (seriesB[idx] / maxVal) * plotH;
            ctx.fillStyle = colorB;
            ctx.fillRect(centerX + 2, pad.top + plotH - hB, barW, hB);

            ctx.fillStyle = "#334155";
            ctx.font = "12px sans-serif";
            ctx.textAlign = "center";
            ctx.fillText(label, centerX, height - 14);
        });
    }

    function drawDoughnutChart(canvas, entries, colors) {
        const info = prepareCanvas(canvas);
        if (!info) return;
        const { ctx, width, height } = info;

        const total = entries.reduce((sum, item) => sum + item.value, 0);
        if (!entries.length || total <= 0) {
            ctx.fillStyle = "#64748b";
            ctx.font = "14px sans-serif";
            ctx.textAlign = "center";
            ctx.fillText("No defect data available", width / 2, height / 2);
            return;
        }

        const cx = width / 2;
        const cy = height / 2;
        const outerR = Math.min(width, height) * 0.38;
        const innerR = outerR * 0.56;

        let startAngle = -Math.PI / 2;
        entries.forEach((entry, idx) => {
            const sliceAngle = (entry.value / total) * Math.PI * 2;
            ctx.beginPath();
            ctx.arc(cx, cy, outerR, startAngle, startAngle + sliceAngle);
            ctx.arc(cx, cy, innerR, startAngle + sliceAngle, startAngle, true);
            ctx.closePath();
            ctx.fillStyle = colors[idx % colors.length];
            ctx.fill();
            startAngle += sliceAngle;
        });

        ctx.fillStyle = "#0f2544";
        ctx.font = "bold 18px sans-serif";
        ctx.textAlign = "center";
        ctx.fillText(String(total), cx, cy + 2);
        ctx.fillStyle = "#64748b";
        ctx.font = "11px sans-serif";
        ctx.fillText("Total", cx, cy + 18);
    }

    function drawSingleBarChart(canvas, labels, values, barColorFn) {
        const info = prepareCanvas(canvas);
        if (!info) return;
        const { ctx, width, height } = info;

        if (!labels.length) {
            ctx.fillStyle = "#64748b";
            ctx.font = "14px sans-serif";
            ctx.textAlign = "center";
            ctx.fillText("No data available", width / 2, height / 2);
            return;
        }

        const pad = { top: 20, right: 18, bottom: 38, left: 48 };
        const plotW = width - pad.left - pad.right;
        const plotH = height - pad.top - pad.bottom;
        const maxVal = Math.max(5, ...values) * 1.2;

        ctx.strokeStyle = "#e2e8f0";
        ctx.fillStyle = "#64748b";
        ctx.font = "11px sans-serif";
        ctx.textAlign = "right";
        for (let i = 0; i <= 4; i++) {
            const val = (maxVal / 4) * i;
            const y = pad.top + plotH - (val / maxVal) * plotH;
            ctx.beginPath();
            ctx.moveTo(pad.left, y);
            ctx.lineTo(pad.left + plotW, y);
            ctx.stroke();
            ctx.fillText(val.toFixed(1) + "%", pad.left - 6, y + 4);
        }

        const groupW = plotW / labels.length;
        const barW = Math.min(38, Math.max(14, groupW * 0.45));

        labels.forEach((label, idx) => {
            const val = values[idx];
            const x = pad.left + groupW * idx + (groupW - barW) / 2;
            const h = (val / maxVal) * plotH;
            ctx.fillStyle = barColorFn ? barColorFn(val) : "#1e4273";
            ctx.fillRect(x, pad.top + plotH - h, barW, h);

            ctx.fillStyle = "#334155";
            ctx.font = "12px sans-serif";
            ctx.textAlign = "center";
            ctx.fillText(label, x + barW / 2, height - 14);
        });
    }

    function initShell() {
        const sidebar = document.getElementById("sidebar");
        const overlay = document.getElementById("sidebarOverlay");
        const toggleBtn = document.getElementById("menuToggle");

        if (toggleBtn && sidebar) {
            toggleBtn.addEventListener("click", function () {
                sidebar.classList.toggle("open");
                if (overlay) overlay.classList.toggle("open");
            });
        }
        if (overlay && sidebar) {
            overlay.addEventListener("click", function () {
                sidebar.classList.remove("open");
                overlay.classList.remove("open");
            });
        }
    }

    // ── Live Dashboard Renderer (from C++ REST API) ───────────
    async function renderDashboard() {
        const Api = global.TextileApi;
        if (!Api) return;

        try {
            const [analytics, defectsRes, machinesRes] = await Promise.all([
                Api.getAnalytics(),
                Api.getDefects(),
                Api.getMachines()
            ]);

            setConnectionStatus(true);

            const batches = analytics.batches || [];
            const defects = defectsRes.records || [];
            const machines = machinesRes.records || [];
            const runningMachines = machines.filter((m) => m.status === "Running").length;

            const elProd = document.getElementById("kpiTotalProduction");
            const elDef = document.getElementById("kpiTotalDefective");
            const elEff = document.getElementById("kpiEfficiency");
            const elMach = document.getElementById("kpiActiveMachines");

            if (elProd) elProd.textContent = formatMetres(analytics.totalProductionQty);
            if (elDef) elDef.textContent = formatMetres(analytics.totalDefectiveQty);
            if (elEff) elEff.textContent = formatPercent(analytics.productionEfficiency);
            if (elMach) elMach.textContent = runningMachines + " / " + machines.length;

            const elBatchSub = document.getElementById("kpiBatchesSub");
            const elDefSub = document.getElementById("kpiDefectPctSub");
            const elStatusSub = document.getElementById("kpiQualityStatusSub");
            if (elBatchSub) elBatchSub.textContent = (analytics.totalBatches || 0) + " batches in production.csv";
            if (elDefSub) elDefSub.textContent = "Defect rate: " + formatPercent(analytics.overallDefectPercent);
            if (elStatusSub) elStatusSub.textContent = "Overall status: " + (analytics.qualityStatus || "-");

            const tbody = document.getElementById("dashboardBatchesBody");
            if (tbody) {
                tbody.innerHTML = batches.length
                    ? batches
                          .map((b) => {
                              return (
                                  "<tr>" +
                                  "<td><strong>" + escapeHtml(b.batchId) + "</strong></td>" +
                                  "<td>" + escapeHtml(b.fabricType) + "</td>" +
                                  '<td class="text-right">' + formatMetres(b.productionQty) + "</td>" +
                                  '<td class="text-right">' + formatMetres(b.defectiveQty) + "</td>" +
                                  '<td class="text-right">' + formatPercent(b.defectPercent) + "</td>" +
                                  '<td><span class="' + getQualityBadgeClass(b.qualityStatus) + '">' +
                                  escapeHtml(b.qualityStatus) + "</span></td>" +
                                  "</tr>"
                              );
                          })
                          .join("")
                    : '<tr><td colspan="6" class="empty-state">No production batches recorded yet.</td></tr>';
            }

            const machBody = document.getElementById("dashboardMachinesBody");
            if (machBody) {
                machBody.innerHTML = machines.length
                    ? machines
                          .map((m) => {
                              return (
                                  "<tr>" +
                                  "<td><strong>" + escapeHtml(m.machineId) + "</strong></td>" +
                                  "<td>" + escapeHtml(m.machineType) + "</td>" +
                                  '<td><span class="' + getMachineBadgeClass(m.status) + '">' +
                                  escapeHtml(m.status) + "</span></td>" +
                                  '<td class="text-right">' + formatNumber(m.operatingHours, 1) + " hrs</td>" +
                                  "</tr>"
                              );
                          })
                          .join("")
                    : '<tr><td colspan="4" class="empty-state">No machines recorded yet.</td></tr>';
            }

            const typeCounts = {};
            defects.forEach((d) => {
                typeCounts[d.defectType] = (typeCounts[d.defectType] || 0) + 1;
            });
            const entries = Object.entries(typeCounts).map(([label, value]) => ({ label, value }));
            const palette = ["#0f2544", "#285591", "#3b82f6", "#f59e0b", "#dc2626"];

            function drawCharts() {
                const prodCanvas = document.getElementById("dashboardProdChart");
                if (prodCanvas) {
                    drawGroupedBarChart(
                        prodCanvas,
                        batches.map((b) => b.batchId),
                        batches.map((b) => b.productionQty),
                        batches.map((b) => b.defectiveQty),
                        "#16325b",
                        "#dc2626"
                    );
                }

                const defectCanvas = document.getElementById("dashboardDefectChart");
                const legendEl = document.getElementById("dashboardDefectLegend");
                if (defectCanvas) drawDoughnutChart(defectCanvas, entries, palette);
                if (legendEl) {
                    legendEl.innerHTML = entries
                        .map((entry, idx) => {
                            return (
                                '<span class="legend-item">' +
                                '<span class="legend-swatch" style="background:' + palette[idx % palette.length] + '"></span>' +
                                escapeHtml(entry.label) + " (" + entry.value + ")" +
                                "</span>"
                            );
                        })
                        .join("");
                }
            }

            drawCharts();
            window.addEventListener("resize", drawCharts);
        } catch (err) {
            setConnectionStatus(false, err.message);
        }
    }

    document.addEventListener("DOMContentLoaded", function () {
        initShell();
        if (document.body.dataset.page === "dashboard") {
            renderDashboard();
        }
    });

    global.TextileApp = {
        THRESHOLDS,
        escapeHtml,
        formatNumber,
        formatMetres,
        formatPercent,
        showAlert,
        clearAlert,
        getQualityBadgeClass,
        getSeverityBadgeClass,
        getMachineBadgeClass,
        setConnectionStatus,
        drawGroupedBarChart,
        drawDoughnutChart,
        drawSingleBarChart
    };
})(window);
