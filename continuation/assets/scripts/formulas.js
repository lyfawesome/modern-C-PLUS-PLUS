document.addEventListener("DOMContentLoaded", () => {
    const content = document.querySelector('[role="main"]');
    if (content && typeof renderMathInElement === "function") {
        renderMathInElement(content, { throwOnError: false });
    }
});
