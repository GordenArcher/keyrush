import { prepareText } from "../../game/text/format.js";
import { decodeUtf8Bytes } from "../../game/text/rules.js";
import { bindFileDrop, readFileBytes } from "../modal/file-drop.js";

const TEXTAREA_ROWS = 12;

// Opens the code composer modal. Users can paste source, pick a file, or drop
// one onto the drop zone; validation happens immediately on file load and again
// on submit so edits in the textarea are still normalized.
export const openCodeModal = (modal, { onSubmit }) => {
  const body = document.createElement("div");
  body.className = "modal-form";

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

  body.append(dropZone, fileInput, textarea, hintEl, errorEl);

  let loadedName = "";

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
    onSubmit({ text: prepared.text, name: loadedName || "pasted-code" });
    modal.close();
  };

  modal.open({
    title: "Code test",
    body,
    actions: [
      { label: "cancel", onClick: () => modal.close() },
      { label: "start test", primary: true, onClick: start },
    ],
  });
};
