(() => {
    const indexUrl = new URL("sections.js", document.currentScript.src);
    const compact = text => text.toLowerCase().replace(/\s+/g, "");
    document.addEventListener("DOMContentLoaded", () => {
        const modal = document.getElementById("mkdocs_search_modal");
        const input = document.getElementById("mkdocs-search-query");
        const output = document.getElementById("mkdocs-search-results");
        if (!modal || !input || !output) return;
        let records;
        let loading = false;

        function render() {
            const query = compact(input.value);
            if (!records) return;
            output.replaceChildren();
            if (!query) return;
            const matches = [];
            for (const item of records) {
                const pos = item.key.indexOf(query);
                const example = item.key.includes("跑一下·" + query + "·");
                const rank = item.head === query || example ? 0 : item.head.includes(query) ? 1 : 2;
                if (rank < 2 || pos >= 0) matches.push({item, rank, pos});
            }
            matches.sort((a, b) => a.rank - b.rank || a.pos - b.pos);
            if (!matches.length) output.textContent = output.dataset.noResultsText;
            for (const {item, pos} of matches.slice(0, 40)) {
                const link = document.createElement("a");
                link.href = item.url;
                link.textContent = item.title;
                const excerpt = document.createElement("p");
                // Find the excerpt in the original text even if spaces were
                // introduced by the highlighter, e.g. std :: forward.
                let start = 0;
                for (let i = 0; i < pos && start < item.body.length; ++start) {
                    if (!/\s/.test(item.body[start])) ++i;
                }
                start = Math.max(0, start - 32);
                excerpt.textContent = (start ? "…" : "") + item.body.slice(start, start + 110)
                    + (start + 110 < item.body.length ? "…" : "");
                output.append(link, excerpt);
            }
        }

        function loadIndex() {
            if (records) return render();
            if (loading) return;
            loading = true;
            const script = document.createElement("script");
            script.src = indexUrl.href;
            script.onload = () => {
                records = window.bookSections.map(([url, title, body]) => ({
                    url, title, body, head: compact(title), key: compact(body)
                }));
                delete window.bookSections;
                render();
            };
            script.onerror = () => {
                loading = false;
                output.textContent = "搜索索引没能打开，请保留整份 site 目录。";
            };
            document.head.append(script);
        }

        modal.addEventListener("show.bs.modal", loadIndex);
        input.addEventListener("input", loadIndex);
        const term = new URLSearchParams(location.search).get("q");
        if (term) {
            input.value = term;
            loadIndex();
        }
    });
})();
