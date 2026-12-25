import { prepareText } from "../../game/text/format.js";
import { decodeUtf8Bytes } from "../../game/text/rules.js";
import { bindFileDrop, readFileBytes } from "../modal/file-drop.js";
import { renderRecentCode } from "./recent-code.js";

const TEXTAREA_ROWS = 12;
const PASTED_NAME = "pasted-code";
const PASTED_LABEL = "pasted snippet";

// Opens the code composer modal. Users can paste source, pick a file, or drop
// one onto the drop zone; validation happens immediately on file load and again
// on submit so edits in the textarea are still normalized. Recent sources are
// listed so previously pasted or opened code can be resumed in one click.
export const openCodeModal = (
  modal,
  { onSubmit, codeLibrary, codeProgress },
) => {
  const body = document.createElement("div");
  body.className = "modal-form";

  const recentEl = document.createElement("div");
  recentEl.className = "recent-list-section";

  const textarea = document.createElement("textarea");
  textarea.className = "modal-textarea";
  textarea.rows = TEXTAREA_ROWS;
  textarea.placeholder = "Paste code here, or choose / drop a source file above.";
  textarea.setAttribute("autofocus", "");

  const dropZone = document.createElement("div");
  dropZone.className = "drop-zone";
  const dropText = document.createElement("span");
  dropText.textContent = "Drop a source file here or";
  const pickButton = document.createElement("button");
  pickButton.type = "button";
  pickButton.className = "modal-btn small";
  pickButton.textContent = "choose file";
  const fileInput = document.createElement("input");
  fileInput.type = "file";
  fileInput.hidden = true;
  fileInput.accept =
    ".txt,.md,.c,.cc,.cpp,.h,.hpp,.go,.rs,.py,.js,.ts,.json,.css,text/*";
  const fileNameEl = document.createElement("span");
  fileNameEl.className = "file-name";

  dropZone.append(dropText, pickButton, fileNameEl);

  const errorEl = document.createElement("p");
  errorEl.className = "modal-error";
  errorEl.setAttribute("role", "alert");

  const hintEl = document.createElement("p");
  hintEl.className = "modal-hint";
  hintEl.textContent =
    "UTF-8 text under 4000 bytes. Enter types newline + auto-indents; Tab fills indentation.";

  body.append(recentEl, dropZone, fileInput, textarea, hintEl, errorEl);

  let loadedName = "";

  const loadEntry = (entry) => {
    textarea.value = entry.text;
    loadedName = entry.name;
    fileNameEl.textContent =
      entry.name === PASTED_NAME ? PASTED_LABEL : entry.name;
    errorEl.textContent = "";
    textarea.focus();
  };

  const removeEntry = (entry) => {
    if (codeLibrary) codeLibrary.remove(entry.name, entry.text);
    refreshRecent();
  };

  const refreshRecent = () => {
    const entries = codeLibrary ? codeLibrary.list() : [];
    renderRecentCode({
      container: recentEl,
      entries,
      progressStore: codeProgress,
      onSelect: loadEntry,
      onRemove: removeEntry,
    });
  };

  const handleFile = async (file) => {
    errorEl.textContent = "";
    try {
      const bytes = await readFileBytes(file);
      const decoded = decodeUtf8Bytes(bytes);
      if (!decoded.ok) {
        errorEl.textContent = `code file ${decoded.error}`;
        return;
      }
      const prepared = prepareText(decoded.text, "code file");
      if (!prepared.ok) {
        errorEl.textContent = prepared.error;
        return;
      }
      textarea.value = prepared.text;
      loadedName = file.name;
      fileNameEl.textContent = file.name;
    } catch {
      errorEl.textContent = "could not read that file";
    }
  };

  pickButton.addEventListener("click", () => fileInput.click());
  bindFileDrop({
    dropZone,
    input: fileInput,
    onFile: (file) => {
      void handleFile(file);
    },
  });

  const start = () => {
    errorEl.textContent = "";
    const prepared = prepareText(textarea.value, "code file");
    if (!prepared.ok) {
      errorEl.textContent = prepared.error;
      return;
    }
    onSubmit({ text: prepared.text, name: loadedName || PASTED_NAME });
    modal.close();
  };

  refreshRecent();

  modal.open({
    title: "Code test",
    body,
    actions: [
      { label: "cancel", onClick: () => modal.close() },
      { label: "start test", primary: true, onClick: start },
    ],
  });
};
