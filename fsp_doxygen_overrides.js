/**
 * Overrides/patches for Doxygen's default JavaScript behavior
 *
 * Note: These overrides assume the following:
 *  - Doxygen v1.14.0 is used with the doxygen-awesome css theme
 */

/**
 * Calls the isDone callback function after each change to the target element
 * until the callback returns true. After that it stops watching for changes.
 */
function observeUntil(target, options, isDone) {
    const observer = new MutationObserver(function () {
        if (isDone()) {
            observer.disconnect();
        }
    });

    // Start observing the target element for changes
    observer.observe(target, options);

    // If the target element is already in the desired state, disconnect the observer
    if (isDone()) {
        observer.disconnect();
    }
}

/**
 * By default Doxygen only expands index.html in the sidebar.
 * This expands the current page in the TOC on load and opens clicked nested TOC items
 * so that child pages are visible after clicking on a parent item.
 */
function initNavigationExpansion() {
    // Doxygen adds the sidebar after this script is loaded, so watch document
    // (documentElement is the <html> tag) until the sidebar's container appears
    // childList = watch for elements being added/removed, subtree = include all descendants
    observeUntil(document.documentElement, { childList: true, subtree: true }, function () {
        const navTreeContents = document.getElementById("nav-tree-contents");
        if (!navTreeContents) {
            // Sidebar doesn't exist yet
            return false;
        }

        // Sidebar exists
        observeNavigationExpansion(navTreeContents);
        return true;
    });
}

/**
 * Expands the current page entry and handles clicks on branches at any depth
 */
function observeNavigationExpansion(navTreeContents) {
    // Handle clicks on navigation items in the TOC
    navTreeContents.addEventListener("click", function (event) {
        if (!(event.target instanceof Element)) {
            // Ignore clicks that are not on an element (ex. text nodes)
            return;
        }

        // Find the closest link element within the clicked item
        const link = event.target.closest(".item > .label > a[href]:not(.nolink)");
        if (!link || !navTreeContents.contains(link)) {
            // Ignore clicks that are not on a valid link within the TOC
            return;
        }

        const linkUrl = new URL(link.href, window.location.href);

        if (linkUrl.pathname !== window.location.pathname || !linkUrl.hash) {
            // If this is a link to a different page or a top-level anchor, let the default browser behavior handle it
            return;
        }

        // Expand sections within the same page before Doxygen scrolls to the anchor
        expandNavigationItem(link.closest("div.item"));

    }, true);

    observeUntil(navTreeContents, {
        childList: true,
        subtree: true,
        attributes: true,
        attributeFilter: ["class"],
    }, function () {
        // Doxygen adds the top-level links after creating the sidebar container
        // ":scope" means "the element querySelectorAll was called on" (in this case navTreeContents),
        // and ">" means "direct child of", so this only matches links at the top level of the tree
        const topLevelLinks = navTreeContents.querySelectorAll(
            ":scope > ul > li > ul.children_ul > li > div.item > span.label > a[href]"
        );

        if (topLevelLinks.length === 0) {
            // Links haven't been added yet, keep observing until they appear
            return false;
        }

        // Find the link whose page (URL) is the page that is currently open.
        const currentPageLink = Array.from(topLevelLinks).find(function (link) {
            return new URL(link.href, window.location.href).pathname === window.location.pathname;
        });

        if (currentPageLink) {
            // Expand the page entry while Doxygen loads the navigation index
            expandNavigationItem(currentPageLink.closest("div.item"));
        }

        // Find the currently selected item in the TOC
        const selectedItem = navTreeContents.querySelector("#selected");
        if (!selectedItem) {
            // If no item is selected in the TOC, keep observing until one appears
            return false;
        }

        // Expand the selected item to make its child pages visible
        expandNavigationItem(selectedItem);
        return true;
    });
}

/**
 * Expands a navigation item in the TOC if it has a collapsed child list.
 */
function expandNavigationItem(item) {
    const expandToggle = item.querySelector(":scope > a");
    if (expandToggle?.querySelector(".arrowhead.closed")) {
        // Click the toggle to expand the child list only if it is currently collapsed,
        // if already open then nothing to do
        expandToggle.click();
    }
}

// Applies navigation overrides before Doxygen renders the sidebar
initNavigationExpansion();

// Applies page overrides that require the document to be ready
document.addEventListener("DOMContentLoaded", function () {
    initSidebarResize();
    initPageOutlines();
});

/**
 * Initializes custom page outlines (right sidebar content) for usage notes group pages
 * Doxygen generates its page outline at runtime but we need to make sure our build-time one is used instead
 * on pages that have it
 */
function initPageOutlines() {
    const PAGE_OUTLINE_DATA_ATTRIBUTE = "data-fsp-custom-page-outline";
    const pageNavContents = document.getElementById("page-nav-contents");
    if (!pageNavContents) {
        return;
    }

    const customOutlineSelector = `ul.page-outline[${PAGE_OUTLINE_DATA_ATTRIBUTE}]`;
    if (pageNavContents.querySelector(customOutlineSelector)) {
        const hideDoxygenOutline = function () {
            const customOutline = pageNavContents.querySelector(customOutlineSelector);
            if (!customOutline) {
                // If this page doesn't have a custom outline, then there's nothing to hide
                return;
            }

            // Hide Doxygen's outline since our custom one will be used instead
            pageNavContents.querySelectorAll(`ul.page-outline:not([${PAGE_OUTLINE_DATA_ATTRIBUTE}])`).forEach(function (outline) {
                outline.setAttribute("aria-hidden", "true");
                outline.hidden = true;
            });

            // Make sure the custom outline is only initialized once even if the pageNavContents
            // is modified multiple times by Doxygen
            if (!customOutline.dataset.fspOutlineInitialized) {
                customOutline.dataset.fspOutlineInitialized = "true";
                connectCustomPageOutlines();
            }
        };

        // Hide Doxygen-generated outlines
        hideDoxygenOutline();

        // Watch for changes in the page navigation contents and hide any Doxygen-generated outlines that appear after the initial load
        // navtree.js may dynamically modify the page navigation contents, so need to observe changes after the first hide
        new MutationObserver(hideDoxygenOutline).observe(pageNavContents, { childList: true, subtree: true });
        return;
    }

    const fixPageOutlineHeadingText = function () {
        updatePageOutlineHeadingText(pageNavContents.querySelector("ul.page-outline"));
    };
    // Update outline labels from the page headings, leaving out anchor
    // and permalink icons. Repeat when the outline's contents change
    // This keeps wrapped labels aligned with the visible heading text
    fixPageOutlineHeadingText();
    new MutationObserver(fixPageOutlineHeadingText).observe(pageNavContents, { childList: true, subtree: true });
}

/**
 * Some headings contain additional elements like anchor/permalink icons that
 * should not be printed in the sidebar label, so remove them from the heading text
 * This is required for text wrapping to work correctly without extra indentation appearing in the outline
 * on Doxygen-generated pages (ex. Starting Development)
 */
function updatePageOutlineHeadingText(outline) {
    if (!outline) {
        return;
    }

    // Find all anchor links within the outline that point to sections within this page
    outline.querySelectorAll("a[href^='#']").forEach(function (link) {
        // Get the anchor ID from the href by stripping the #
        const target = document.getElementById(link.getAttribute("href").substring(1));
        if (!target) {
            return;
        }
        // Use the target itself if it is a heading; otherwise look for
            // a heading that contains it
        const heading = isHeading(target) ? target : target.closest("h1, h2, h3, h4, h5, h6");
        if (!heading) {
            return;
        }

        const headingCopy = heading.cloneNode(true);
        headingCopy.querySelectorAll("a.anchor, .permalink").forEach(function (element) {
            element.remove();
        });
        const label = headingCopy.textContent.trim();
        if (label) {
            // Replace nested anchor markup and whitespace with visible heading text
            if (link.querySelector("a.anchor, .permalink") || link.textContent.trim() !== label) {
                link.textContent = label;
            }
        }
    });
}
// Checks if the given element is a heading (h1-h6)
function isHeading(element) {
    return /^H[1-6]$/.test(element.tagName);
}

/**
 * Connect interleaved custom page outlines for pages containing both Markdown and Doxygen-generated sections
 * to scroll tracking and navigation
 */
function connectCustomPageOutlines() {
    // Only initialize custom page outlines if the page has the data attribute set for custom outlines
    const toc = document.querySelector("#page-nav-contents ul.page-outline[data-fsp-custom-page-outline]");
    if (!toc) {
        return;
    }

    const docContent = document.getElementById("doc-content");
    if (!docContent) {
        return;
    }

    // Resolve each TOC link to the heading element used by the scroll tracker
    // Markdown links target an <a class="anchor"> inside the heading, while API links
    // target the heading itself. Both should resolve to the visible heading element
    const allNodes = [];
    toc.querySelectorAll("a[href]").forEach(function (link) {
        const id = link.getAttribute("href").substring(1); // Extract the ID from the href attribute, removing the leading '#'
        const anchor = document.getElementById(id);   // Find the element with the corresponding ID in the document
        if (!anchor) {
            // No corresponding element found in the document for this TOC link
            return;
        }
        // Track the heading associated with the sidebar link. This is needed to make
        // highlight-as-you-scroll work when the link points to an anchor inside
        // the heading. For example, a sidebar link can target an ID defined on
        // an anchor inside the heading:
        // <h2 class="memtitle">
        //   <a class="anchor" id="gae4cc2bba5d6aeaadd9f4d43948fca5ac"></a>
        //   R_CRC_Open(...)
        let heading = anchor;
        if (!isHeading(anchor)) {
            // Use the target itself if it is a heading; otherwise look for
            // a heading that contains it
            const closestHeading = anchor.closest("h1, h2, h3, h4, h5, h6");
            if (closestHeading) {
                heading = closestHeading;
            }
        }
        allNodes.push({ id: id, el: heading });
    });

    // Handle user click on a TOC link and jump to the relevant section
    toc.querySelectorAll("a[href]").forEach(function (link) {
        link.addEventListener("click", function (event) {
        event.preventDefault();

        // Get the ID from the link and find the matching element in the page
        const anchorId = link.getAttribute("href").substring(1);
        const anchor = document.getElementById(anchorId);
        if (!anchor) return;

        // Scroll to the heading associated with this sidebar link
        let target = anchor;
        if (!isHeading(anchor)) {
            // Use the target itself if it is a heading; otherwise look for
            // a heading that contains it
            const closestHeading = anchor.closest("h1, h2, h3, h4, h5, h6");
            if (closestHeading) {
                target = closestHeading;
            }
        }

        // Convert the target's page position into a scroll position relative to #doc-content
        const targetPosition = target.getBoundingClientRect().top;
        const contentOffset = docContent.getBoundingClientRect().top;
        const targetScrollTop = targetPosition - contentOffset + docContent.scrollTop;

        // Move the scrollable documentation area to the user's selected heading using smooth scrolling
        // Use the distance to estimate when to update the URL in browsers without scrollend support
        const duration = Math.max(50, Math.min(500, Math.abs(targetPosition - contentOffset)));
        let finished = false;
        const finishScroll = function () {
            if (finished) {
                return;
            }
            finished = true;
            docContent.removeEventListener("scrollend", finishScroll);
            // Update the URL when scrolling ends, or when the fallback timer expires
            history.replaceState(null, "", "#" + anchorId);
            if (typeof Cookie !== "undefined" && Cookie.eraseSetting) {
                // Erase the navigation path cookie to reset the stored scroll position
                Cookie.eraseSetting("navpath");
            }
        };
        docContent.addEventListener("scrollend", finishScroll, { once: true });
        window.setTimeout(finishScroll, duration + 100);
        docContent.scrollTo({ top: targetScrollTop, behavior: "smooth" });
        });
    });

    // A heading is considered active after it reaches the top of the scrollable content area
    // Having a buffer prevents the active item from changing too late because
    // of small spacing differences between the outline and the document headings
    const headingTopBufferPx = 48;

    // Mark the matching outline item as active. Doxygen's CSS uses the "vis" class to
    // highlight this item and fade the items that follow it so that the user can easily see
    // which section is currently active
    const setActiveHeading = function (activeId) {
        toc.querySelectorAll("li.vis").forEach(function (item) {
            item.classList.remove("vis");
        });
        if (!activeId) return;
        const activeItem = document.getElementById("nav-" + activeId);
        if (activeItem) {
            activeItem.classList.add("vis");
            activeItem.scrollIntoView({ block: "nearest" });
        }
    };

    // Iterate through all headings to determine which one is currently active
    const updateActiveHeading = function () {
        const contentTop = docContent.getBoundingClientRect().top;
        let activeId = null;
        for (let index = 0; index < allNodes.length; index++) {
            const headingTop = allNodes[index].el.getBoundingClientRect().top;
            if (headingTop - contentTop <= headingTopBufferPx) {
                activeId = allNodes[index].id;
            } else {
                break;
            }
        }
        setActiveHeading(activeId || (allNodes.length ? allNodes[0].id : null));
    };

    // The documentation body is the scroll container, so recalculate the active heading
    // whenever the user scrolls within the documentation body
    docContent.addEventListener("scroll", updateActiveHeading);

    // IntersectionObserver reports when a heading enters or leaves the visible part of the content area
    if (allNodes.length && "IntersectionObserver" in window) {
        const observer = new IntersectionObserver(updateActiveHeading, {
            root: docContent,
            // Treat the top edge of #doc-content as the boundary we care about
            rootMargin: "0px 0px -100% 0px",
            threshold: 0
        });
        allNodes.forEach(function (node) {
            observer.observe(node.el);
        });
    }

    // Set the correct item before the user scrolls for the first time
    updateActiveHeading();
}


/**
 * Doxygen awesome theme fixes the left sidebar width and there's a bug
 * in Doxygen v1.14.0 regarding the right page outline sidebar resizing. Control
 * both here so that both are resizable.
 *
 * In general:
 *
 *   left width + document width + right width = available page width
 *
 * - The left sidebar cannot become narrower than its configured minimum
 * - However the right sidebar can be fully collapsed (width=0)
 * - Dragging one sidebar should not change the other sidebar (can occur using default
 *   Doxygen resize code due to Doxygen bug in v1.14.0)
 * - Both sidebars never can get so large that they don't leave room for the
 *   the configured minimum document content width
 *
 * If the browser window gets smaller, reduce the right sidebar first,
 * reduce the left sidebar only if necessary.
 */
function initSidebarResize() {
    const sideNav = document.getElementById("side-nav");
    const pageNav = document.getElementById("page-nav");

    if (!sideNav) {
        return;
    }

    const root = document.documentElement;
    const rootStyle = root.style;
    const cssProperties = getComputedStyle(root);

    // Note: This must match the desktop breakpoint in the CSS
    // but this limit is chosen by Doxygen and has been the same for many versions
    const desktopLayout = window.matchMedia("(min-width: 768px)");

    // Extract the minimum widths from the CSS properties
    // Note that these must be specified in pixels (px) for parsefloat to work and strip the "px"
    const minSideNavWidthPx = parseFloat(cssProperties.getPropertyValue("--fsp-side-nav-min-width"));
    const minContentWidthPx = parseFloat(cssProperties.getPropertyValue("--fsp-content-min-width"));
    const pageNavWidthPx = parseFloat(cssProperties.getPropertyValue("--fsp-page-nav-width"));

    let leftWidthPx = minSideNavWidthPx;
    let rightWidthPx = pageNavWidthPx ? pageNavWidthPx : 0;

    // Setup drag state. A null handle means that user is not currently dragging a sidebar
    let dragHandle = null;
    let dragSide = null;       // "left" or "right"
    let dragPointerId = null;
    let startX = 0;
    let startWidthPx = 0;

    function clamp(value, minimum, maximum) {
        return Math.max(minimum, Math.min(value, maximum));
    }

    /**
     * Returns the total space available for the 2 sidebars to occupy
     */
    function getSidebarAvailableSpacePx() {
        // If the browser window is too narrow to fit both the left minimum and the
        // document minimum, use the left minimum. At that point it's not possible
        // to guarantee both the browser and doc minima
        return Math.max(
            minSideNavWidthPx,
            //clientWidth excludes the browser's vertical scrollbar
            root.clientWidth - minContentWidthPx
        );
    }

    /**
    * Adjusts the sidebars to fit within the available window space
     */
    function fitToWindow() {
        if (!desktopLayout.matches) {
            return; // Not in desktop layout, no need to adjust sidebars
        }

        const freePx = getSidebarAvailableSpacePx();

        // Clamp the left and right sidebar widths to fit within the available space
        leftWidthPx = clamp(leftWidthPx, minSideNavWidthPx, freePx);
        rightWidthPx = clamp(rightWidthPx, 0, freePx - leftWidthPx);

        // Update the CSS properties to reflect the new sidebar widths
        rootStyle.setProperty("--fsp-side-nav-width", leftWidthPx + "px");
        rootStyle.setProperty("--fsp-page-nav-width", rightWidthPx + "px");
    }

    /**
    * Finds the resize handle element associated with the given event, if any
     */
    function findResizeHandle(event) {
        return event.target.closest(
            "#side-nav .ui-resizable-e, " +
            "#side-nav #splitbar, " +
            "#page-nav #page-nav-resize-handle"
        );
    }

    /**
    * Handles the beginning of a drag operation on a sidebar resize handle
     */
    function onDragBegin(event) {
        if (!desktopLayout.matches || // Not in desktop layout, ignore drag
            dragHandle !== null || // A drag operation is already in progress
            !event.isPrimary || // Ignore non-primary pointer events (such as secondary mouse buttons)
            event.button !== 0) { // Only respond to left mouse button
            return;
        }

        const handle = findResizeHandle(event);

        if (!handle) {
            return;
        }

        // Prevent text selection during drag
        event.preventDefault();
        // Prevent Doxygen from starting its own drag handling
        event.stopImmediatePropagation();

        // Initialize drag state for the newly started drag operation
        dragHandle = handle;
        dragPointerId = event.pointerId;
        dragSide = handle.id === "page-nav-resize-handle" ? "right" : "left";

        startX = event.clientX;
        startWidthPx = dragSide === "left" ? leftWidthPx : rightWidthPx;

        /*
         * Keep receiving this pointer's events when it moves away from
         * the handle
         */
        handle.setPointerCapture(event.pointerId);
        document.body.classList.add("resizing");
    }

    /**
     * Handles sidebar resizing during a drag operation
     */
    function onDragMove(event) {
        if (dragHandle === null || event.pointerId !== dragPointerId) {
            return;
        }

        // Prevent text selection during drag
        event.preventDefault();

        const freePx = getSidebarAvailableSpacePx();
        const pxMoved = event.clientX - startX;

        if (dragSide === "left") {
            // Moving right makes the left sidebar wider
            leftWidthPx = clamp(
                startWidthPx + pxMoved,
                minSideNavWidthPx,
                freePx - rightWidthPx
            );
        } else {
            // Moving left makes the right sidebar wider
            rightWidthPx = clamp(
                startWidthPx - pxMoved,
                0,
                freePx - leftWidthPx
            );
        }

        // Update the CSS custom properties to reflect the new sidebar widths
        rootStyle.setProperty("--fsp-side-nav-width", leftWidthPx + "px");
        rootStyle.setProperty("--fsp-page-nav-width", rightWidthPx + "px");
    }

    /**
     * Handles release of the drag operation
     */
    function stopDrag() {
        if (dragHandle === null) {
            return;
        }

        const handle = dragHandle;
        const pointerId = dragPointerId;

        // Clear state before releasing capture
        dragHandle = null;
        dragSide = null;
        dragPointerId = null;

        document.body.classList.remove("resizing");

        // Release pointer capture if it was previously acquired
        if (handle.hasPointerCapture(pointerId)) {
            handle.releasePointerCapture(pointerId);
        }
    }

    /**
     * Handles the end of a drag operation
     */
    function onDragEnd(event) {
        if (event.pointerId === dragPointerId) {
            stopDrag();
        }
    }

    /**
    * In case Doxygen uses a mouse event rather than a pointer event,
    * block their mouse-down handler on our handles
     */
    function blockDoxygenMouseDown(event) {
        if (desktopLayout.matches && findResizeHandle(event)) {
            event.preventDefault();
            event.stopImmediatePropagation();
        }
    }

    function onWindowResize() {
        // Old drag coordinates are no longer valid after a layout change
        stopDrag();
        // Adjust the layout to fit the new window size
        fitToWindow();
    }

    // Use the capture phase to intercept handle presses before Doxygen's bubble handlers
    document.addEventListener("pointerdown", onDragBegin, true);
    document.addEventListener("mousedown", blockDoxygenMouseDown, true);
    document.addEventListener("pointermove", onDragMove, true);
    document.addEventListener("pointerup", onDragEnd, true);
    document.addEventListener("pointercancel", onDragEnd, true);
    document.addEventListener("lostpointercapture", onDragEnd, true);

    // Avoid leaving the page in a dragging state after focus/layout changes
    window.addEventListener("blur", stopDrag);
    window.addEventListener("resize", onWindowResize);

    // Avoid an empty outline column on pages without a page outline
    if (!pageNav) {
        rootStyle.setProperty("--fsp-page-nav-width", "0px");
    }

    // Fit the layout to the current window size
    fitToWindow();
}