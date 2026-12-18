---
name: book-splitting
description: Map a whole textbook PDF (hundreds of pages) to chapters and sections with exact page ranges, once, so later runs read only the pages they need. Use for /map-book, and when /add-section needs pages for a book with no map yet.
---

# Mapping a book PDF

The owner drops the whole PDF in `<books>/<Author — Title>/`. Never ask them to split it.

## Steps
1. Run `python3 scripts/book_map.py "<pdf>" --out "<books>/<Author — Title>/book-map.md"`.
   It reads the PDF's bookmarks (outline) and writes chapter and section page ranges.
2. **No bookmarks?** The script prints the text of the first 25 pages. Find the printed table
   of contents, then the **page offset**: the PDF page where printed page 1 sits (check two
   chapters with `pdftotext -f N -l N` to confirm). Write the map by hand in the same format.
3. **Check the map**: for 3 sections spread through the book, extract the first page
   (`pdftotext -f <first> -l <first> -layout`) and confirm the section heading is there.
4. The map lives next to the PDF (never in the repo, never in the vault).
5. **Scans** (DF-G1): run `pdfx inspect` from Python (`PdfExtractor().inspect(pdf).page_types`). If most pages are
   `scanned-ocr` (a scan with a hidden OCR text layer, e.g. Resnick), add the line `scan: ocr-layer` under the
   `pdf:` line. `run_section.py cut` then stops on this book, because pdftotext reads such a layer with garbled math.

## Map format (book-map.md)
```text
# <Author — Title> · book map
pdf: <file name> · pages: <total> · offset: <pdf page of printed page 1>
scan: ocr-layer        (only for scans with a hidden OCR layer; see step 5)
| Chapter | Section | Title | PDF pages |
|---|---|---|---|
| 5 | 5.1 | Introduction | 186–189 |
```

## Using it
`/add-section <book> <section>` reads the map and passes only that section's pages (plus one
page either side) to note-extractor: `pdftotext -f <a> -l <b> -layout` and `pdftoppm -f <a> -l <b>`.
A section over 25 pages is split by its subheadings into parts, one run each.
