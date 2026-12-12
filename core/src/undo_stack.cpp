#include "mammut/undo_stack.h"

#include "mammut/document.h"
#include "mammut/error.h"

#include <fstream>
#include <random>
#include <string>
#include <system_error>

// Undo model from the original (taken from Ceres): every entry is a slot in a
// temporary file. Undo swaps the document with the slot below the current
// position, redo with the slot at it, so each slot always holds the state
// on the other side of the step.

namespace mammut {

namespace fs = std::filesystem;

UndoStack::UndoStack()
{
    std::random_device rd;
    directory_ = fs::temp_directory_path() / ("mammut-undo-" + std::to_string(rd()) + std::to_string(rd()));
}

UndoStack::~UndoStack()
{
    std::error_code ec;
    fs::remove_all(directory_, ec);
}

void UndoStack::set_limit(std::size_t limit)
{
    limit_ = limit;
}

fs::path UndoStack::new_file()
{
    std::error_code ec;
    fs::create_directories(directory_, ec);
    if (ec)
        throw Error("Could not create directory for undo data: " + ec.message());
    return directory_ / ("undo-" + std::to_string(counter_++) + ".f32");
}

void UndoStack::write(const fs::path& file, const Document& doc)
{
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(doc.data()),
              static_cast<std::streamsize>(doc.samples().size() * sizeof(float)));
    if (!out)
        throw Error("Could not make undo, problem saving data to " + file.string());
}

void UndoStack::read(const fs::path& file, Document& doc)
{
    std::ifstream in(file, std::ios::binary);
    in.read(reinterpret_cast<char*>(doc.data()),
            static_cast<std::streamsize>(doc.samples().size() * sizeof(float)));
    if (!in)
        throw Error("Trouble reading undo data from temporary file " + file.string());
}

void UndoStack::push(const Document& doc)
{
    auto file = new_file();
    write(file, doc);

    std::error_code ec;
    while (entries_.size() > position_) {
        fs::remove(entries_.back(), ec);
        entries_.pop_back();
    }
    entries_.push_back(file);
    position_ = entries_.size();

    while (limit_ != 0 && entries_.size() > limit_) {
        fs::remove(entries_.front(), ec);
        entries_.erase(entries_.begin());
        --position_;
    }
}

void UndoStack::swap_with(std::size_t index, Document& doc)
{
    auto file = new_file();
    write(file, doc);
    read(entries_[index], doc);
    std::error_code ec;
    fs::remove(entries_[index], ec);
    entries_[index] = file;
}

void UndoStack::undo(Document& doc)
{
    if (!can_undo())
        return;
    swap_with(position_ - 1, doc);
    --position_;
}

void UndoStack::redo(Document& doc)
{
    if (!can_redo())
        return;
    swap_with(position_, doc);
    ++position_;
}

void UndoStack::discard_last()
{
    if (!can_undo())
        return;
    // Drop the step itself and any redo steps above it.
    std::error_code ec;
    while (entries_.size() >= position_) {
        fs::remove(entries_.back(), ec);
        entries_.pop_back();
    }
    position_ = entries_.size();
}

void UndoStack::clear()
{
    std::error_code ec;
    for (const auto& file : entries_)
        fs::remove(file, ec);
    entries_.clear();
    position_ = 0;
}

}
