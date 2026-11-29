/*
 * ============================================================
 *  api.js
 *  Textile Production and Defect Monitoring System
 * ------------------------------------------------------------
 *  REST API client connecting the frontend to the C++17 Crow
 *  backend server at http://localhost:18080.
 * ============================================================
 */

(function (global) {
    "use strict";

    const rawApiUrl =
        typeof global.TEXTILE_API_URL === "string" && global.TEXTILE_API_URL.trim()
            ? global.TEXTILE_API_URL.trim()
            : "https://textile-production-defect-monitoring.onrender.com";

    const API_BASE_URL = rawApiUrl.replace(/\/+$/, "");

    async function request(path, options) {
        const url = API_BASE_URL + path;
        const opts = options || {};
        const headers = Object.assign(
            {
                Accept: "application/json"
            },
            opts.body ? { "Content-Type": "application/json" } : {},
            opts.headers || {}
        );
        const config = Object.assign({}, opts, { headers });

        let response;
        try {
            response = await fetch(url, config);
        } catch (networkErr) {
            throw new Error(
                "Backend server is unavailable at " +
                    API_BASE_URL +
                    ". Please start the C++ Crow server."
            );
        }

        let payload = null;
        const text = await response.text();
        if (text) {
            try {
                payload = JSON.parse(text);
            } catch (parseErr) {
                payload = { error: text };
            }
        }

        if (!response.ok) {
            const msg =
                (payload && payload.error) ||
                "Request failed with HTTP status " + response.status;
            throw new Error(msg);
        }

        return payload;
    }

    global.TextileApi = {
        API_BASE_URL,

        getProduction() {
            return request("/api/production", { method: "GET" });
        },

        createProduction(record) {
            return request("/api/production", {
                method: "POST",
                body: JSON.stringify(record)
            });
        },

        getDefects() {
            return request("/api/defects", { method: "GET" });
        },

        createDefect(record) {
            return request("/api/defects", {
                method: "POST",
                body: JSON.stringify(record)
            });
        },

        getMachines() {
            return request("/api/machines", { method: "GET" });
        },

        createMachine(record) {
            return request("/api/machines", {
                method: "POST",
                body: JSON.stringify(record)
            });
        },

        getAnalytics() {
            return request("/api/analytics", { method: "GET" });
        },

        getInventory() {
            return request("/api/inventory", { method: "GET" });
        },

        getReports() {
            return request("/api/reports", { method: "GET" });
        }
    };
})(window);
