export const readFileBytes = async (file) =>
  new Uint8Array(await file.arrayBuffer());

// Wires a hidden file input plus a drop zone to one callback. The input is
// cleared after each pick so selecting the same file again still fires change.
export const bindFileDrop = ({ dropZone, input, onFile }) => {
  const handle = (file) => {
    if (!file) return;
    onFile(file);
  };
  input.addEventListener("change", () => {
    handle(input.files[0]);
    input.value = "";
  });
  dropZone.addEventListener("dragover", (event) => {
    event.preventDefault();
    dropZone.classList.add("dragging");
  });
  dropZone.addEventListener("dragleave", () => {
    dropZone.classList.remove("dragging");
  });
  dropZone.addEventListener("drop", (event) => {
    event.preventDefault();
    dropZone.classList.remove("dragging");
    handle(event.dataTransfer.files[0]);
  });
};
