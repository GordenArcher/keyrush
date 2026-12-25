import { prepareCustomText } from "../../game/text/format.js";

const TEXTAREA_ROWS = 8;

// Custom prose/poem composer. Submitting normalizes spaces while preserving
// punctuation, capitals, and line breaks for the normal word Spotlight Lane.
export const openTextModal = (modal, { onSubmit }) => {
  const body = document.createElement("div");
  body.className = "modal-form";

  const textarea = document.createElement("textarea");
  textarea.className = "modal-textarea";
  textarea.rows = TEXTAREA_ROWS;
  textarea.placeholder = "Type or paste a sentence, quote, or poem...";
  textarea.setAttribute("autofocus", "");

  const hintEl = document.createElement("p");
  hintEl.className = "modal-hint";
  hintEl.textContent =
    "Spaces collapse, line breaks stay; Enter types a newline. UTF-8, max 4000 bytes, untimed.";

  const errorEl = document.createElement("p");
  errorEl.className = "modal-error";
  errorEl.setAttribute("role", "alert");

  body.append(textarea, hintEl, errorEl);

  const start = () => {
    errorEl.textContent = "";
    const prepared = prepareCustomText(textarea.value);
    if (!prepared.ok) {
      errorEl.textContent = prepared.error;
      return;
    }
    onSubmit({ text: prepared.text });
    modal.close();
  };

  modal.open({
    title: "Custom text test",
    body,
    actions: [
      { label: "cancel", onClick: () => modal.close() },
      { label: "start test", primary: true, onClick: start },
    ],
  });
};
