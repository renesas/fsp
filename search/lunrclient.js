"use strict";

/* Lunr search client for Doxygen 1.14.0 with doxygen-awesome theme. */

const LUNR_MAX_RESULTS          = 50;  // Maximum number of search results to display
const LUNR_DEBOUNCE_MS          = 200; // Debounce time for search input as you type
const MIN_WILDCARD_LENGTH       = 3;   // Minimum length of a term to apply wildcard search to avoid excessive matches for short searches
const RESULTS_MAX_HEIGHT_PIXELS = 400; // Maximum height of the search results window
const SEARCH_INIT_RETRY_MS      = 25;
const SEARCH_INIT_MAX_RETRIES   = 40;

let lunrIndex = null;
let debounceTimer = 0;
let blurTimer = 0;
let searchInitialized = false;
let cachedSearchElements = null;

const escapeHtml = (unsafe) =>
    String(unsafe)
        .replace(/&/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;")
        .replace(/"/g, "&quot;")
        .replace(/'/g, "&#039;");

// Gets the Lunr index, loading it lazily if necessary
const getLunrIndex = () => {
    if (!lunrIndex) {
        lunrIndex = lunr.Index.load(LUNR_DATA);
    }
    return lunrIndex;
};

// Doxygen's menu.js injects #MSearchBox and #MSearchField into #searchBoxPos1 (desktop)/#searchBoxPos2(mobile)
// and reinjects them on every window.resize in the resetState() function. So we need to always
// retrieve them before referencing to avoid acting on a stale reference.
const getSearchBox   = () => document.getElementById("MSearchBox");
const getField = () => document.getElementById("MSearchField");

// Resolves and caches Doxygen's static search UI elements on first call (ie elements that doxygen never recreates).
const getStaticSearchElements = () => {
    if (!cachedSearchElements) {
        // Lazy load so we don't need to figure out exactly when Doxygen has finished loading these,
        // by the time the user has started searching, these elements will be available.
        const searchResultsWindow = document.getElementById("MSearchResultsWindow");
        const results   = document.getElementById("SRResults");
        const loading   = document.getElementById("Loading");
        const searching = document.getElementById("Searching");
        const noMatches = document.getElementById("NoMatches");
        if (searchResultsWindow && results && loading && searching && noMatches) {
            cachedSearchElements = { window: searchResultsWindow, results, loading, searching, noMatches };
        }
    }
    return cachedSearchElements;
};

// Positions and sizes the search results window relative to the search box
const positionResultsWindow = () => {
    const box = getSearchBox();
    const searchElements = getStaticSearchElements();
    if (!box || !searchElements) {
        return;
    }
    const rect = box.getBoundingClientRect();

    // Measure content height, but cap it at the available viewport space and the configured maximum.
    // This makes sure the search box won't extend below the available viewport space.
    searchElements.window.style.setProperty("height", "auto", "important");
    const availableBelow = Math.max(0, window.innerHeight - rect.bottom);
    const availableAbove = Math.max(0, rect.top);
    const placeAbove = availableBelow < 200 && availableAbove > availableBelow;
    const availableHeight = placeAbove ? availableAbove : availableBelow;
    const height = Math.min(searchElements.window.scrollHeight, RESULTS_MAX_HEIGHT_PIXELS, availableHeight);
    searchElements.window.style.setProperty("height", `${height}px`, "important");

    // Position the results window directly below the search box and align its width with the box
    searchElements.window.style.setProperty("position",  "fixed",             "important");
    searchElements.window.style.setProperty("top",       `${placeAbove ? rect.top - height : rect.bottom}px`, "important");
    searchElements.window.style.setProperty("left",      `${rect.left}px`,    "important");
    searchElements.window.style.setProperty("right",     "auto",              "important");
    searchElements.window.style.setProperty("width",     `${rect.width}px`,   "important");
    searchElements.window.style.setProperty("transform", "none",              "important");
};

// Keep the fixed results window aligned with the search box after the viewport or page layout changes.
const repositionIfOpen = () => {
    const searchElements = getStaticSearchElements();
    if (searchElements?.window.style.display === "block") {
        positionResultsWindow();
    }
};

// Tokenizes a string into an array of terms for Lunr queries
const tokenize = (text) => lunr.tokenizer(text)
    .map((token) => lunr.trimmer(token))
    .filter(Boolean)
    .map((token) => token.toString());

// By default Lunr treats queries as "OR". Require lets us treat as "AND" (ex. "sci" AND "uart")
const requiredTermOptions = () => ({ presence: lunr.Query.presence.REQUIRED });

////////////////// Search Query types //////////////////

// Runs a query on the Lunr index looking for all terms to be present.
// Example: runAllTermsQuery(idx, ["apple", "banana"]) returns all documents containing both "apple" and "banana"
const runAllTermsQuery = (idx, tokens) =>
    idx.query((q) => {
        tokens.forEach((term) => q.term(term, requiredTermOptions()));
    });

// Runs a typeahead query
// Example: runTypeaheadQuery(idx, ["app"]) returns all documents containing terms starting with "app"
const runTypeaheadQuery = (idx, tokens) => {
    if(tokens.length === 0) return [];

    const lastTerm = tokens[tokens.length - 1];
    // If final term is very short, skip typeahead to avoid excessive matches.
    if (lastTerm.length < MIN_WILDCARD_LENGTH) return [];

    // Find matches that start with the last term typed by the user.
    // Ex. if the tokens are ["banana", "app"] then "app" might get expanded to ["apple", "application", "appetizer"]
    const prefixTerms = Object.keys(idx.invertedIndex)
        .filter((term) => term.startsWith(lastTerm));
    const queryTerms = prefixTerms.length ? prefixTerms : [lastTerm];
    const matches = new Map();

    // Search for each term that could match the user's typeahead input.
    // Ex. if the last term typed is "app", it will search "apple", "application", "appetizer", etc.
    queryTerms.forEach((term) => {
        try {
            // Query for the current typeahead term and all preceding required terms.
            const results = idx.query((q) => {
                tokens.slice(0, -1).forEach((requiredTerm) => {
                    q.term(requiredTerm, requiredTermOptions());
                });
                q.term(term, requiredTermOptions());
            });
            // Save the results
            results.forEach((match) => matches.set(match.ref, match));
        } catch {
        }
    });

    return [...matches.values()];
};

// Lunr's index fields are boosted when the index is built: title > symbol name > description > keywords > body.
// Search ranking should therefore remain one relevance score instead of recreating field weights here.
const rankResults = (results, exactRefs = new Set()) => {
    return results
    .map((match) => ({
        match,
        exactRank: exactRefs.has(match.ref) ? 0 : 1
    }))
    .sort((left, right) =>
        right.match.score - left.match.score ||
        left.exactRank - right.exactRank
    )
    .map(({ match }) => match);
};

////////////////// End Search Query types //////////////////

// Runs the search
const runSearch = (query) => {
    const idx = getLunrIndex();
    const tokens = tokenize(query);
    if (!tokens.length) return [];

    // Run the exact match query first to get results that match all tokens exactly.
    const exactResults = runAllTermsQuery(idx, tokens);
    // Collect the references of the exact matches to avoid duplication in typeahead results.
    const exactRefs = new Set(exactResults.map((match) => match.ref));
    // Run the typeahead query for the last token, excluding exact matches.
    const typeaheadResults = runTypeaheadQuery(idx, tokens)
        .filter((match) => !exactRefs.has(match.ref));

    // Combine exact and typeahead results, then rank them.
    return rankResults(exactResults.concat(typeaheadResults), exactRefs).slice(0, LUNR_MAX_RESULTS);
};

// Builds the HTML for a single search result row.
const buildResultRow = (match, query) => {
    const item = PREVIEW_LOOKUP[match.ref];
    if (!item) return "";

    const resultUrl = new URL(item.l, document.baseURI);
    resultUrl.searchParams.set("highlight", query);
    const href = resultUrl.href;
    const title = escapeHtml(item.t);
    const safeHref   = escapeHtml(href);
    const safeRef    = escapeHtml(match.ref);
    // Parent groups distinguish pages that share a visible title, such as
    // Connectivity under Modules versus Connectivity under Interfaces.
    const hierarchy = item.h?.length
        ? `<span class="fsp-search-hierarchy">${item.h.map(escapeHtml).join(" &raquo; ")}</span>`
        : "";

    // Keep the title and breadcrumbs in one link while retaining Doxygen's standard result layout
    // so that the styling automatically works
    return `
        <div class="SRResult" id="SR_${safeRef}" style="display:block;">
            <div class="SREntry">
                <a class="SRSymbol" href="${safeHref}">${title}${hierarchy}</a>
            </div>
        </div>`;
};

// Renders the search results for the given query.
const renderResults = (query) => {
    const searchElements = getStaticSearchElements();
    if (!searchElements) return;

    searchElements.loading.style.display   = "none";
    searchElements.searching.style.display = "none";

    if (!query) {
        // No query entered, hide the results and the results window.
        searchElements.window.style.display = "none";
        searchElements.results.innerHTML    = "";
        return;
    }

    let matches = [];
    try {
        matches = runSearch(query);
    } catch {
        matches = []; // malformed query
    }

    if (matches.length === 0) {
        // No matches found, display the "No Matches" message.
        searchElements.results.innerHTML       = "";
        searchElements.noMatches.style.display = "block";
        searchElements.window.style.display    = "block";
        positionResultsWindow();
        return;
    }

    // Matches found, hide the "No Matches" message and display the results and results summary.
    searchElements.noMatches.style.display = "none";
    const resultRows = matches.map((match) => buildResultRow(match, query)).filter(Boolean);
    const resultLabel = resultRows.length === 1 ? "result" : "results";
    const resultHeader = `<div class="SRStatus fsp-search-count">Found ${resultRows.length} ${resultLabel} for <span class="result-query">${escapeHtml(query)}</span>`;
    searchElements.results.innerHTML = resultHeader + resultRows.join("");

    searchElements.window.style.display = "block";
    positionResultsWindow();
};

const closeResults = () => {
    clearTimeout(debounceTimer);
    debounceTimer = 0;
    getStaticSearchElements()?.window.style.setProperty("display", "none");
};


// Clear the pending debounced search and render results immediately.
const runPendingSearch = () => {
    clearTimeout(debounceTimer);
    debounceTimer = 0;
    renderResults(getField()?.value.trim() ?? "");
};

const onSearchInput = (event) => {
    clearTimeout(debounceTimer); // Cancel any previously scheduled search.
    if (event.isComposing) return;
    debounceTimer = setTimeout(() => renderResults(getField()?.value.trim() ?? ""), LUNR_DEBOUNCE_MS); // Schedule the search after the debounce delay.
};

const getResultItems = () => [...(getStaticSearchElements()?.results.querySelectorAll(".SRSymbol") ?? [])];

// Focus the result item adjacent to current
const updateSearchResultFocus = (current, direction) => {
    const items = getResultItems();
    const next  = items[items.indexOf(current) + direction];
    if (next) {
        next.focus();
    } else if (direction < 0) {
        getField()?.focus();
    }
};

// Handle keyboard navigation from search box focus
const onSearchKeydown = (event) => {
    if (event.isComposing || event.keyCode === 229) return;
    if (event.key === "Escape") {
        closeResults();
        return;
    }

    // Clear debounce timer and execute search before navigating in case user hits enter/down
    // before debounce time has elapsed. This makes sure we're not acting based on the previous search.
    if (event.key === "ArrowDown" || event.key === "Enter") {
        event.preventDefault();
        runPendingSearch();
    }

    if (event.key === "ArrowDown") {
        getResultItems()[0]?.focus();
    } else if (event.key === "Enter") {
        getStaticSearchElements()?.results.querySelector(".SRSymbol")?.click(); // Click the first search result
    }
};

// Handle keyboard navigation of search results
const onSearchResultKeydown = (event) => {
    const current = event.target.closest(".SRSymbol");
    if (!current) return;

    if (event.key === "ArrowDown") {
        event.preventDefault();
        updateSearchResultFocus(current, 1);
    } else if (event.key === "ArrowUp") {
        event.preventDefault();
        updateSearchResultFocus(current, -1);
    } else if (event.key === "Escape") {
        event.preventDefault();
        closeResults();
        getField()?.focus(); // Return focus to the search field when closing results
    }
};

const overrideDoxygenSearch = () => {
    // Doxygen creates searchBox (its SearchBox instance) from an inline <script>
    // so it should be defined here as of Doxygen v1.14.0
    if (typeof searchBox === "undefined") {
        console.debug("searchBox is undefined.");
        return false;
    }

    // Override doxygen's default search behavior
    searchBox.OnSearchFieldChange = function () {};
    searchBox.OnSearchFieldFocus = function () {};
    searchBox.OnSearchSelectShow = function () { return false; };
    searchBox.OnSearchSelectHide = function () { return false; };
    searchBox.OnSearchSelectKey = function () { return false; };
    searchBox.CloseResultsWindow = function () { closeResults(); };

    return true;
};

const initializeLunrSearch = (retryCount = 0) => {
    if (searchInitialized) return;

    // Wait briefly in case this client was loaded before that script, or if it was injected after load.
    if (!overrideDoxygenSearch()) {
        if (retryCount < SEARCH_INIT_MAX_RETRIES) {
            setTimeout(() => initializeLunrSearch(retryCount + 1), SEARCH_INIT_RETRY_MS);
        } else {
            console.warn("Lunr search initialization failed.");
        }
        return;
    }

    searchInitialized = true;

    // Add our custom search event listeners.
    document.addEventListener("input", (event) => {
        if (event.target.id === "MSearchField") onSearchInput(event);
    });
    document.addEventListener("keydown", (event) => {
        if (event.target.id === "MSearchField") {
            onSearchKeydown(event);
        } else if (event.target.closest?.(".SRSymbol")) {
            onSearchResultKeydown(event);
        }
    });
    document.addEventListener("focus", (event) => {
        if (event.target.id !== "MSearchField") return;
        clearTimeout(blurTimer);
        getSearchBox()?.classList.add("MSearchBoxActive");
        getSearchBox()?.classList.remove("MSearchBoxInactive");
    }, true); // focus doesn't bubble
    document.addEventListener("blur", (event) => {
        if (event.target.id !== "MSearchField") return;
        clearTimeout(blurTimer);
        blurTimer = setTimeout(() => {
            getSearchBox()?.classList.add("MSearchBoxInactive");
            getSearchBox()?.classList.remove("MSearchBoxActive");
        }, 200);
    }, true); // blur doesn't bubble
    document.addEventListener("click", (event) => {
        const box = getSearchBox();
        const searchElements = getStaticSearchElements();
        if (!searchElements) return;
        if (
            searchElements.window.style.display === "block" &&
            !box?.contains(event.target) &&
            !searchElements.window.contains(event.target)
        ) {
            closeResults();
        }
    });
    window.addEventListener("resize", repositionIfOpen);
    window.addEventListener("scroll", (event) => {
        // Don't rewrite the results window while the user is scrolling inside it.
        const resultsWindow = getStaticSearchElements()?.window;
        if (resultsWindow && event.target instanceof Element && resultsWindow.contains(event.target)) {
            return;
        }
        repositionIfOpen();
    }, true);
};

if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", () => initializeLunrSearch(), { once: true });
} else {
    initializeLunrSearch();
}

