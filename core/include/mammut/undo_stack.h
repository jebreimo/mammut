#pragma once

#include <cstddef>
#include <filesystem>
#include <vector>

namespace mammut {

class Document;

// Undo history of a document's spectrum. Each entry is stored in a temporary
// file, since spectra can be large.
class UndoStack {
public:
    UndoStack();
    ~UndoStack();
    UndoStack(const UndoStack&) = delete;
    UndoStack& operator=(const UndoStack&) = delete;

    // Maximum number of undo steps; 0 means unlimited.
    void set_limit(std::size_t limit);
    std::size_t limit() const { return limit_; }

    // Saves the document's current spectrum. Discards any redo steps.
    // Throws mammut::Error if the data cannot be written.
    void push(const Document& doc);

    bool can_undo() const { return position_ > 0; }
    bool can_redo() const { return position_ < entries_.size(); }
    std::size_t undo_count() const { return position_; }
    // Number of steps, undoable and redoable.
    std::size_t size() const { return entries_.size(); }

    // Restores the previous spectrum and keeps the current one for redo.
    void undo(Document& doc);
    // Restores the spectrum that the last undo replaced.
    void redo(Document& doc);

    // Removes the most recent undo step without restoring it, for an
    // operation that failed without changing the document.
    void discard_last();

    void clear();

private:
    std::filesystem::path new_file();
    void write(const std::filesystem::path& file, const Document& doc);
    void read(const std::filesystem::path& file, Document& doc);
    void swap_with(std::size_t index, Document& doc);

    std::filesystem::path directory_;
    std::vector<std::filesystem::path> entries_;
    std::size_t position_ = 0;
    std::size_t limit_ = 300000;
    std::size_t counter_ = 0;
};

}
