// Copyright 2024 FTXUI Task Manager Example
// A task management application with search, filter, and batch operations
#include <algorithm>
#include <string>
#include <vector>
#include <memory>

#include "ftxui/component/app.hpp"
#include "ftxui/component/component.hpp"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/component_options.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

using namespace ftxui;

// Task status enumeration
enum class TaskStatus { Pending, Completed };

// TaskItem structure - renamed to avoid conflict with ftxui::Task
struct TaskItem {
  int id;
  std::string title;
  std::string description;
  TaskStatus status;
  bool selected;  // For batch operations
};

// Filter type enumeration
enum class FilterType { All, Pending, Completed };

// Convert filter type to string
const char* FilterTypeToString(FilterType type) {
  switch (type) {
    case FilterType::All: return "全部任务";
    case FilterType::Pending: return "未完成";
    case FilterType::Completed: return "已完成";
  }
  return "Unknown";
}

// Main task manager component
class TaskManager {
 public:
  TaskManager() {
    // Initialize with some sample tasks
    tasks_ = {
        {1, "完成项目文档", "编写API文档和用户手册", TaskStatus::Pending, false},
        {2, "修复登录bug", "用户反馈的登录问题需要修复", TaskStatus::Completed, false},
        {3, "优化数据库查询", "慢查询优化", TaskStatus::Pending, false},
        {4, "更新依赖库", "升级第三方库到最新版本", TaskStatus::Pending, false},
        {5, "编写单元测试", "为核心模块添加测试覆盖", TaskStatus::Completed, false},
        {6, "代码审查", "审查团队成员提交的代码", TaskStatus::Pending, false},
        {7, "部署生产环境", "将新版本部署到服务器", TaskStatus::Pending, false},
        {8, "备份数据库", "定期备份重要数据", TaskStatus::Completed, false},
    };
    next_id_ = 9;

    // Initialize filter options
    filter_options_ = {"全部任务", "未完成", "已完成"};
  }

  // Get filtered and searched tasks
  std::vector<TaskItem*> GetFilteredTasks() {
    std::vector<TaskItem*> result;
    for (auto& task : tasks_) {
      // Apply status filter
      FilterType filter = current_filter();
      if (filter == FilterType::Pending && task.status != TaskStatus::Pending) {
        continue;
      }
      if (filter == FilterType::Completed && task.status != TaskStatus::Completed) {
        continue;
      }

      // Apply search filter
      if (!search_query_.empty()) {
        if (task.title.find(search_query_) == std::string::npos &&
            task.description.find(search_query_) == std::string::npos) {
          continue;
        }
      }

      result.push_back(&task);
    }
    return result;
  }

  // Add a new task
  void AddTask(const std::string& title, const std::string& description) {
    tasks_.push_back({next_id_++, title, description, TaskStatus::Pending, false});
  }

  // Toggle task status
  void ToggleTaskStatus(int id) {
    for (auto& task : tasks_) {
      if (task.id == id) {
        task.status = (task.status == TaskStatus::Pending) ? TaskStatus::Completed : TaskStatus::Pending;
        break;
      }
    }
  }

  // Toggle task selection
  void ToggleTaskSelection(int id) {
    for (auto& task : tasks_) {
      if (task.id == id) {
        task.selected = !task.selected;
        break;
      }
    }
  }

  // Batch complete selected tasks
  void BatchCompleteSelected() {
    for (auto& task : tasks_) {
      if (task.selected && task.status == TaskStatus::Pending) {
        task.status = TaskStatus::Completed;
        task.selected = false;  // Clear selection after operation
      }
    }
  }

  // Get count of selected pending tasks
  int GetSelectedPendingCount() const {
    int count = 0;
    for (const auto& task : tasks_) {
      if (task.selected && task.status == TaskStatus::Pending) {
        count++;
      }
    }
    return count;
  }

  // Clear all selections
  void ClearSelections() {
    for (auto& task : tasks_) {
      task.selected = false;
    }
  }

  // Getters and setters
  std::string& search_query() { return search_query_; }
  int& filter_selected() { return filter_selected_; }
  FilterType current_filter() const {
    switch (filter_selected_) {
      case 0: return FilterType::All;
      case 1: return FilterType::Pending;
      case 2: return FilterType::Completed;
      default: return FilterType::All;
    }
  }
  const std::vector<std::string>& filter_options() const { return filter_options_; }

 private:
  std::vector<TaskItem> tasks_;
  int next_id_;
  std::string search_query_;
  int filter_selected_ = 0;  // 0: All, 1: Pending, 2: Completed
  std::vector<std::string> filter_options_;
};

int main() {
  auto screen = App::TerminalOutput();
  TaskManager task_manager;

  // Input fields for adding new tasks
  std::string new_task_title;
  std::string new_task_description;
  bool show_add_form = false;

  // Create input components
  Component input_search = Input(&task_manager.search_query(), "搜索任务...");
  Component input_title = Input(&new_task_title, "任务标题");
  Component input_description = Input(&new_task_description, "任务描述");

  // Filter toggle
  Component filter_toggle = Toggle(&task_manager.filter_options(), &task_manager.filter_selected());

  // Buttons
  auto btn_add_task = Button("+ 新建任务", [&] {
    show_add_form = true;
  });

  auto btn_confirm_add = Button("确认添加", [&] {
    if (!new_task_title.empty()) {
      task_manager.AddTask(new_task_title, new_task_description);
      new_task_title.clear();
      new_task_description.clear();
      show_add_form = false;
    }
  });

  auto btn_cancel_add = Button("取消", [&] {
    new_task_title.clear();
    new_task_description.clear();
    show_add_form = false;
  });

  auto btn_batch_complete = Button("批量完成", [&] {
    task_manager.BatchCompleteSelected();
  });

  auto btn_clear_selection = Button("清除选择", [&] {
    task_manager.ClearSelections();
  });

  // Main renderer
  auto main_renderer = Renderer(
      Container::Vertical({
          input_search,
          filter_toggle,
          btn_add_task,
          btn_batch_complete,
          btn_clear_selection,
          input_title,
          input_description,
          btn_confirm_add,
          btn_cancel_add,
      }),
      [&] {
        // Get filtered tasks
        auto filtered_tasks = task_manager.GetFilteredTasks();

        // Build task list elements
        Elements task_elements;
        int selected_pending = task_manager.GetSelectedPendingCount();

        // Header with stats
        int total = 0, pending = 0, completed = 0;
        for (const auto& task : filtered_tasks) {
          total++;
          if (task->status == TaskStatus::Pending) pending++;
          else completed++;
        }

        task_elements.push_back(
            hbox({
                text("任务列表") | bold,
                filler(),
                text("总计: " + std::to_string(total) + " | "),
                text("未完成: " + std::to_string(pending)) | color(Color::Yellow),
                text(" | "),
                text("已完成: " + std::to_string(completed)) | color(Color::Green),
            }) | border
        );

        // Search and filter bar
        task_elements.push_back(
            hbox({
                text("搜索: "),
                input_search->Render() | size(HEIGHT, EQUAL, 1) | size(WIDTH, GREATER_THAN, 20),
                filler(),
                text("筛选: "),
                filter_toggle->Render(),
            }) | border
        );

        // Batch operation bar
        if (selected_pending > 0) {
          task_elements.push_back(
              hbox({
                  text("已选择 " + std::to_string(selected_pending) + " 个未完成任务") | color(Color::Cyan),
                  filler(),
                  btn_batch_complete->Render() | color(Color::Green),
                  text(" "),
                  btn_clear_selection->Render(),
              }) | border
          );
        }

        // Add task button
        task_elements.push_back(
            hbox({
                btn_add_task->Render(),
                filler(),
            })
        );

        // Add task form (conditionally shown)
        if (show_add_form) {
          task_elements.push_back(
              vbox({
                  hbox({text("标题: "), input_title->Render() | size(HEIGHT, EQUAL, 1) | size(WIDTH, GREATER_THAN, 30)}),
                  hbox({text("描述: "), input_description->Render() | size(HEIGHT, EQUAL, 1) | size(WIDTH, GREATER_THAN, 30)}),
                  hbox({btn_confirm_add->Render(), text(" "), btn_cancel_add->Render()}),
              }) | border | color(Color::Blue)
          );
        }

        // Task list
        if (filtered_tasks.empty()) {
          task_elements.push_back(
              hcenter(vcenter(text("没有找到任务") | dim))
          );
        } else {
          for (auto* task : filtered_tasks) {
            bool is_completed = task->status == TaskStatus::Completed;

            // Checkbox for selection
            auto checkbox = Checkbox(
                "",
                &task->selected,
                CheckboxOption::Simple()
            );

            // Status indicator
            auto status_text = is_completed
                ? text("[已完成]") | color(Color::Green)
                : text("[未完成]") | color(Color::Yellow);

            // Task title (with strikethrough if completed)
            auto title_text = is_completed
                ? text(task->title) | strikethrough | dim
                : text(task->title) | bold;

            // Task description
            auto desc_text = text(task->description) | dim;

            // Toggle status button
            int task_id = task->id;
            auto btn_toggle = Button(is_completed ? "标记未完成" : "标记完成", [&, task_id] {
              task_manager.ToggleTaskStatus(task_id);
            });

            Elements row_elements;
            row_elements.push_back(checkbox->Render() | size(WIDTH, EQUAL, 4));
            row_elements.push_back(status_text | size(WIDTH, EQUAL, 8));
            
            Elements title_desc_elements;
            title_desc_elements.push_back(title_text);
            title_desc_elements.push_back(desc_text);
            row_elements.push_back(vbox(std::move(title_desc_elements)) | flex);
            
            row_elements.push_back(btn_toggle->Render());
            
            auto task_row = hbox(std::move(row_elements)) | border;

            task_elements.push_back(task_row);
          }
        }

        return vbox(std::move(task_elements)) | frame | border;
      }
  );

  screen.Loop(main_renderer);
  return 0;
}
