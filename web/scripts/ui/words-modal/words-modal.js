import {
  prepareWordList,
  prepareWordListBytes,
} from "../../game/words/word-bank.js";
import { bindFileDrop, readFileBytes } from "../modal/file-drop.js";

const TEXTAREA_ROWS = 7;
const DEFAULT_BANK_NAME = "custom bank";

// Custom word-bank composer for generated word/time tests. Inline text and
// uploaded files share the same parser; applying a bank restarts word/time
// tests, while clearing restores the compiled bank. Applied banks are saved
// by the controller so the sidebar can apply them again in one click.
export const openWordsModal = (modal, { currentWords = [], onSubmit }) => {
  const body = document.createElement("div");
  body.className = "modal-form";

  const dropZone = document.createElement("div");
  dropZone.className = "drop-zone";
  const dropText = document.createElement("span");
  dropText.textContent = "Drop a word-list file here or";
  const pickButton = document.createElement("button");
  pickButton.type = "button";
  pickButton.className = "modal-btn small";
  pickButton.textContent = "choose file";
  const fileInput = document.createElement("input");
  fileInput.type = "file";
  fileInput.hidden = true;
  fileInput.accept = ".txt,.csv,.md,text/*";
  const fileNameEl = document.createElement("span");
  fileNameEl.className = "file-name";
  dropZone.append(dropText, pickButton, fileNameEl);

  const textarea = document.createElement("textarea");
  textarea.className = "modal-textarea";
  textarea.rows = TEXTAREA_ROWS;
  textarea.placeholder = "apple, banana, cherry\nor one word per line";
  textarea.value = currentWords.join("\n");
  textarea.setAttribute("autofocus", "");

  const hintEl = document.createElement("p");
  hintEl.className = "modal-hint";
  hintEl.textContent =
    "Split on spaces, commas, or newlines. UTF-8, max 20 KB; works with word/time tests, punctuation, numbers, and seeds.";

  const errorEl = document.createElement("p");
  errorEl.className = "modal-error";
  errorEl.setAttribute("role", "alert");
  body.append(dropZone, fileInput, textarea, hintEl, errorEl);

  let loadedName = "";

  const handleFile = async (file) => {
    errorEl.textContent = "";
    try {
      const bytes = await readFileBytes(file);
      const prepared = prepareWordListBytes(bytes);
      if (!prepared.ok) {
        errorEl.textContent = prepared.error;
        return;
      }
      // Show the parsed entries one per line so the textarea matches exactly
      // what applying the bank will use.
      textarea.value = prepared.words.join("\n");
      loadedName = file.name;
      fileNameEl.textContent = file.name;
    } catch {
      errorEl.textContent = "could not read that word list file";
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

  const apply = () => {
    errorEl.textContent = "";
    const prepared = prepareWordList(textarea.value);
    if (!prepared.ok) {
      errorEl.textContent = prepared.error;
      return;
    }
    onSubmit(prepared.words, loadedName || DEFAULT_BANK_NAME);
    modal.close();
  };

  const clear = () => {
    onSubmit(null);
    modal.close();
  };

  modal.open({
    title: "Custom word bank",
    body,
    actions: [
      { label: "clear bank", onClick: clear },
      { label: "cancel", onClick: () => modal.close() },
      { label: "apply", primary: true, onClick: apply },
    ],
  });
};
