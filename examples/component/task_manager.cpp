// Copyright 2024 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
// A task manager application demonstrating search, filter, and batch operations.

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "ftxui/component/app.hpp"
#include "ftxui/component/captured_mouse.hpp"
#include "ftxui/component/component.hpp"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/component_options.hpp"
#include "ftxui/dom/elements.hpp"

using namespace ftxui;

struct TodoItem {
  std::string title;
  bool completed = false;
  bool selected = false;
};

class TodoList {
 public:
  std::vector<TodoItem> items_;
  std::string search_query_;
  int filter_state_ = 0;

  void AddItem(const std::string& title) {
    items_.push_back({title, false, false});
  }

  void RemoveItem(size_t index) {
    if (index < items_.size()) {
      items_.erase(items_.begin() + index);
    }
  }

  void ToggleCompleted(size_t index) {
    if (index < items_.size()) {
      items_[index].completed = !items_[index].completed;
    }
  }

  void ToggleSelected(size_t index) {
    if (index < items_.size()) {
      items_[index].selected = !items_[index].selected;
    }
  }

  void BatchComplete() {
    for (auto& item : items_) {
      if (item.selected) {
        item.completed = true;
        item.selected = false;
      }
    }
  }

  void SelectAll() {
    for (auto& item : items_) {
      item.selected = true;
    }
  }

  void DeselectAll() {
    for (auto& item : items_) {
      item.selected = false;
    }
  }

  std::vector<size_t> GetFilteredIndices() const {
    std::vector<size_t> indices;
    for (size_t i = 0; i < items_.size(); ++i) {
      const TodoItem& item = items_[i];

      if (!search_query_.empty()) {
        if (item.title.find(search_query_) == std::string::npos) {
          continue;
        }
      }

      if (filter_state_ == 1 && item.completed) {
        continue;
      }
      if (filter_state_ == 2 && !item.completed) {
        continue;
      }

      indices.push_back(i);
    }
    return indices;
  }

  int GetSelectedCount() const {
    int count = 0;
    for (const TodoItem& item : items_) {
      if (item.selected) {
        count++;
      }
    }
    return count;
  }

  int GetCompletedCount() const {
    int count = 0;
    for (const TodoItem& item : items_) {
      if (item.completed) {
        count++;
      }
    }
    return count;
  }

  size_t TotalCount() const {
    return items_.size();
  }
};

int main() {
  TodoList todo_list;

  todo_list.AddItem("Learn FTXUI library");
  todo_list.AddItem("Implement task search feature");
  todo_list.AddItem("Add status filter functionality");
  todo_list.AddItem("Create batch complete feature");
  todo_list.AddItem("Write documentation");
  todo_list.AddItem("Test the application");
  todo_list.AddItem("Review code quality");
  todo_list.AddItem("Deploy to production");

  auto screen = App::TerminalOutput();

  std::string new_item_title;
  int menu_selected = 0;

  auto input_new_item = Input(&new_item_title, "Enter new task...");

  std::vector<std::string> filter_entries = {
      "All Tasks",
      "Active Tasks",
      "Completed Tasks",
  };

  auto filter_toggle = Toggle(&filter_entries, &todo_list.filter_state_);

  auto search_input = Input(&todo_list.search_query_, "Search tasks...");

  auto button_style = ButtonOption::Animated();
  button_style.transform = [](const EntryState& s) {
    auto element = text(s.label);
    if (s.focused) {
      element |= bold;
    }
    return element | center | borderEmpty | flex;
  };

  auto styled_btn_add = Button("Add Task", [&] {
    if (!new_item_title.empty()) {
      todo_list.AddItem(new_item_title);
      new_item_title.clear();
    }
  }, button_style);

  auto styled_btn_batch = Button("Batch Complete", [&] {
    todo_list.BatchComplete();
  }, button_style);

  auto styled_btn_select_all = Button("Select All", [&] {
    todo_list.SelectAll();
  }, button_style);

  auto styled_btn_deselect = Button("Deselect All", [&] {
    todo_list.DeselectAll();
  }, button_style);

  auto styled_btn_quit = Button("Quit", screen.ExitLoopClosure(), button_style);

  auto top_controls = Container::Horizontal({
      styled_btn_add,
      styled_btn_batch,
      styled_btn_select_all,
      styled_btn_deselect,
      styled_btn_quit,
  });

  auto search_filter_container = Container::Horizontal({
      search_input,
      filter_toggle,
  });

  auto main_container = Container::Vertical({
      input_new_item,
      search_filter_container,
      top_controls,
  });

  auto renderer = Renderer(main_container, [&] {
    std::vector<size_t> filtered_indices = todo_list.GetFilteredIndices();

    std::vector<Element> item_elements;
    for (size_t idx : filtered_indices) {
      const TodoItem& item = todo_list.items_[idx];

      std::string checkbox = item.selected ? "[x] " : "[ ] ";
      std::string status = item.completed ? "[DONE] " : "        ";

      auto item_text = text(checkbox + status + item.title);

      if (item.completed) {
        item_text |= dim;
        item_text |= strikethrough;
      }

      if (item.selected) {
        item_text |= bgcolor(Color::Blue);
      }

      item_elements.push_back(item_text);
    }

    Element item_list;
    if (item_elements.empty()) {
      item_list = text("No tasks found") | dim | center;
    } else {
      item_list = vbox(item_elements);
    }

    size_t total = todo_list.TotalCount();
    int completed = todo_list.GetCompletedCount();
    int selected = todo_list.GetSelectedCount();
    size_t filtered_count = filtered_indices.size();

    return vbox({
        text("================================================================") | bold,
        text("                    TASK MANAGER                                ") | bold | center,
        text("================================================================") | bold,
        separator(),
        hbox(text("New Task: "), input_new_item->Render()) | border,
        separator(),
        hbox({
            vbox({text("Search: "), search_input->Render()}) | flex | border,
            vbox({text("Filter: "), filter_toggle->Render()}) | border,
        }),
        separator(),
        text("Controls:") | bold,
        top_controls->Render(),
        separator(),
        hbox({
            text("Tasks (") | bold,
            text(std::to_string(filtered_count)) | color(Color::Cyan),
            text(" shown / ") | bold,
            text(std::to_string(total)) | color(Color::Green),
            text(" total)") | bold,
            filler(),
            text("Completed: ") | bold,
            text(std::to_string(completed)) | color(Color::Green),
            text(" | Selected: ") | bold,
            text(std::to_string(selected)) | color(Color::Yellow),
        }),
        separator(),
        text("Press [Enter] to toggle selection, [Space] to toggle completion") | dim,
        separator(),
        item_list | vscroll_indicator | frame | size(HEIGHT, LESS_THAN, 15) | border,
        separator(),
        text("Instructions:") | bold,
        text("  - Type in Search box to filter tasks by title (real-time)"),
        text("  - Use Filter toggle to show All/Active/Completed tasks"),
        text("  - Click Select All or Deselect All for batch selection"),
        text("  - Click Batch Complete to mark all selected tasks as done"),
        text("  - Search and Filter work together"),
    }) | border | size(WIDTH, LESS_THAN, 80);
  });

  auto event_handler = CatchEvent(renderer, [&](Event event) {
    std::vector<size_t> filtered_indices = todo_list.GetFilteredIndices();

    if (event == Event::Return) {
      if (!filtered_indices.empty() && menu_selected >= 0 &&
          static_cast<size_t>(menu_selected) < filtered_indices.size()) {
        size_t item_idx = filtered_indices[menu_selected];
        todo_list.ToggleSelected(item_idx);
      }
      return true;
    }

    if (event == Event::Character(' ')) {
      if (!filtered_indices.empty() && menu_selected >= 0 &&
          static_cast<size_t>(menu_selected) < filtered_indices.size()) {
        size_t item_idx = filtered_indices[menu_selected];
        todo_list.ToggleCompleted(item_idx);
      }
      return true;
    }

    if (event == Event::ArrowUp) {
      if (menu_selected > 0) {
        menu_selected--;
      }
      return true;
    }

    if (event == Event::ArrowDown) {
      if (!filtered_indices.empty() &&
          static_cast<size_t>(menu_selected) < filtered_indices.size() - 1) {
        menu_selected++;
      }
      return true;
    }

    if (event == Event::Character('a') || event == Event::Character('A')) {
      todo_list.SelectAll();
      return true;
    }

    if (event == Event::Character('d') || event == Event::Character('D')) {
      todo_list.DeselectAll();
      return true;
    }

    if (event == Event::Character('b') || event == Event::Character('B')) {
      todo_list.BatchComplete();
      return true;
    }

    if (event == Event::Character('q') || event == Event::Character('Q')) {
      screen.Exit();
      return true;
    }

    return false;
  });

  screen.Loop(event_handler);
  return 0;
}
