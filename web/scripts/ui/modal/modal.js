const FOCUSABLE =
  'button:not([disabled]), textarea:not([disabled]), input:not([disabled]), select:not([disabled]), [href], [tabindex]:not([tabindex="-1"])';

// Reusable modal shell: backdrop click, close button, Escape, and focus trap
// live here so code/text/word-bank composers only build their body fields.
export const createModalShell = ({
  backdrop,
  dialog,
  titleEl,
  bodyEl,
  actionsEl,
  closeButton,
}) => {
  let lastFocus = null;

  const close = () => {
    if (backdrop.hidden) return;
    backdrop.hidden = true;
    bodyEl.replaceChildren();
    actionsEl.replaceChildren();
    if (lastFocus && typeof lastFocus.focus === "function") lastFocus.focus();
  };

  closeButton.addEventListener("click", close);
  backdrop.addEventListener("mousedown", (event) => {
    if (event.target === backdrop) close();
  });

  document.addEventListener("keydown", (event) => {
    if (backdrop.hidden) return;
    if (event.key === "Escape") {
      event.preventDefault();
      close();
      return;
    }
    if (event.key !== "Tab") return;
    const focusable = Array.from(dialog.querySelectorAll(FOCUSABLE)).filter(
      (element) => !element.hidden,
    );
    if (focusable.length === 0) {
      event.preventDefault();
      return;
    }
    const first = focusable[0];
    const last = focusable[focusable.length - 1];
    if (event.shiftKey && document.activeElement === first) {
      event.preventDefault();
      last.focus();
    } else if (!event.shiftKey && document.activeElement === last) {
      event.preventDefault();
      first.focus();
    }
  });

  const open = ({ title, body, actions }) => {
    lastFocus = document.activeElement;
    titleEl.textContent = title;
    bodyEl.replaceChildren(body);
    actionsEl.replaceChildren();
    actions.forEach((action) => {
      const button = document.createElement("button");
      button.type = "button";
      button.className = `modal-btn${action.primary ? " primary" : ""}`;
      button.textContent = action.label;
      if (action.disabled) button.disabled = true;
      button.addEventListener("click", action.onClick);
      actionsEl.appendChild(button);
    });
    backdrop.hidden = false;
    const focusTarget =
      body.querySelector("[autofocus]") ||
      body.querySelector(FOCUSABLE) ||
      actionsEl.querySelector(FOCUSABLE);
    if (focusTarget) requestAnimationFrame(() => focusTarget.focus());
  };

  return { open, close, isOpen: () => !backdrop.hidden };
};
