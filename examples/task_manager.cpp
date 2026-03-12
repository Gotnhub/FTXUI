// Copyright 2024 FTXUI Task Manager Example
// A task management application with search, filter, and batch operations
#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include "ftxui/component/app.hpp"
#include "ftxui/component/component.hpp"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/component_options.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

using namespace ftxui;

enum class TaskStatus { Pending, Completed };

struct TodoTask {
  int id;
  std::string title;
  std::string description;
  TaskStatus status;
  bool selected;
};

enum class FilterType { All, Pending, Completed };

class TaskManager {
 public:
  TaskManager() {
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
    filter_options_ = {"全部任务", "未完成", "已完成"};
  }

  std::vector<TodoTask*> GetFilteredTasks() {
    std::vector<TodoTask*> result;
    for (auto& task : tasks_) {
      if (current_filter() == FilterType::Pending && task.status != TaskStatus::Pending) {
        continue;
      }
      if (current_filter() == FilterType::Completed && task.status != TaskStatus::Completed) {
        continue;
      }
      if (!search_query_.empty()) {
        if (task.title.find(search_query_) == std::string::npos) {
          continue;
        }
      }
      result.push_back(&task);
    }
    return result;
  }

  void AddTask(const std::string& title, const std::string& description) {
    tasks_.push_back({next_id_++, title, description, TaskStatus::Pending, false});
  }

  void ToggleTaskStatus(int id) {
    for (auto& task : tasks_) {
      if (task.id == id) {
        task.status = (task.status == TaskStatus::Pending) ? TaskStatus::Completed : TaskStatus::Pending;
        break;
      }
    }
  }

  void BatchCompleteSelected() {
    for (auto& task : tasks_) {
      if (task.selected && task.status == TaskStatus::Pending) {
        task.status = TaskStatus::Completed;
        task.selected = false;
      }
    }
  }

  int GetSelectedPendingCount() const {
    int count = 0;
    for (const auto& task : tasks_) {
      if (task.selected && task.status == TaskStatus::Pending) {
        count++;
      }
    }
    return count;
  }

  void ClearSelections() {
    for (auto& task : tasks_) {
      task.selected = false;
    }
  }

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
  std::vector<TodoTask> tasks_;
  int next_id_;
  std::string search_query_;
  int filter_selected_ = 0;
  std::vector<std::string> filter_options_;
};

int main() {
  auto screen = App::TerminalOutput();
  TaskManager task_manager;

  std::string new_task_title;
  std::string new_task_description;
  bool show_add_form = false;

  auto task_list_container = Container::Vertical({});

  std::function<void()> update_task_list;

  auto TaskItem = [&](TodoTask* task) {
    auto container = Container::Horizontal({});

    auto checkbox_option = CheckboxOption();
    checkbox_option.transform = [](const EntryState& s) {
      auto prefix = text(s.state ? "[X] " : "[ ] ");
      return hbox({prefix}) | (s.focused ? focus : nothing);
    };
    auto checkbox = Checkbox("", &task->selected, checkbox_option);

    auto btn_label = (task->status == TaskStatus::Completed) ? "标记未完成" : "标记完成";
    auto btn_toggle = Button(btn_label, [&, id = task->id] {
      task_manager.ToggleTaskStatus(id);
      update_task_list();
    });

    container->Add(checkbox);
    container->Add(btn_toggle);

    return Renderer(container, [=] {
      bool is_completed = task->status == TaskStatus::Completed;
      auto status_text = is_completed
          ? text("[已完成]") | color(Color::Green)
          : text("[未完成]") | color(Color::Yellow);
      auto title_text = is_completed
          ? text(task->title) | strikethrough | dim
          : text(task->title) | bold;
      auto desc_text = text(task->description) | dim;

      return hbox({
          checkbox->Render() | size(WIDTH, EQUAL, 4),
          status_text | size(WIDTH, EQUAL, 8),
          vbox({title_text, desc_text}) | flex,
          btn_toggle->Render(),
      }) | border;
    });
  };

  update_task_list = [&] {
    task_list_container->DetachAllChildren();
    auto filtered = task_manager.GetFilteredTasks();
    for (auto* task : filtered) {
      task_list_container->Add(TaskItem(task));
    }
  };

  auto input_option = InputOption();
  input_option.on_change = [&] { update_task_list(); };
  Component input_search = Input(&task_manager.search_query(), "搜索任务...", input_option);

  Component input_title = Input(&new_task_title, "任务标题");
  Component input_description = Input(&new_task_description, "任务描述");

  auto filter_option = MenuOption::Toggle();
  filter_option.on_change = [&] { update_task_list(); };
  Component filter_toggle = Menu(&task_manager.filter_options(), &task_manager.filter_selected(), filter_option);

  auto btn_add_task = Button("+ 新建任务", [&] {
    show_add_form = true;
  });

  auto btn_confirm_add = Button("确认添加", [&] {
    if (!new_task_title.empty()) {
      task_manager.AddTask(new_task_title, new_task_description);
      new_task_title.clear();
      new_task_description.clear();
      show_add_form = false;
      update_task_list();
    }
  });

  auto btn_cancel_add = Button("取消", [&] {
    new_task_title.clear();
    new_task_description.clear();
    show_add_form = false;
  });

  auto btn_batch_complete = Button("批量完成", [&] {
    task_manager.BatchCompleteSelected();
    update_task_list();
  });

  auto btn_clear_selection = Button("清除选择", [&] {
    task_manager.ClearSelections();
  });

  update_task_list();

  auto main_container = Container::Vertical({
      input_search,
      filter_toggle,
      btn_add_task,
      btn_batch_complete,
      btn_clear_selection,
      task_list_container,
  });

  auto main_renderer = Renderer(main_container, [&] {
    auto filtered_tasks = task_manager.GetFilteredTasks();
    int selected_pending = task_manager.GetSelectedPendingCount();

    int total = 0, pending = 0, completed = 0;
    for (const auto& task : filtered_tasks) {
      total++;
      if (task->status == TaskStatus::Pending) pending++;
      else completed++;
    }

    Elements task_elements;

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

    task_elements.push_back(
        hbox({
            text("搜索: "),
            input_search->Render() | size(HEIGHT, EQUAL, 1) | size(WIDTH, GREATER_THAN, 20),
            filler(),
            text("筛选: "),
            filter_toggle->Render(),
        }) | border
    );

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

    task_elements.push_back(
        hbox({
            btn_add_task->Render(),
            filler(),
        })
    );

    if (show_add_form) {
      task_elements.push_back(
          vbox({
              hbox({text("标题: "), input_title->Render() | size(HEIGHT, EQUAL, 1) | size(WIDTH, GREATER_THAN, 30)}),
              hbox({text("描述: "), input_description->Render() | size(HEIGHT, EQUAL, 1) | size(WIDTH, GREATER_THAN, 30)}),
              hbox({btn_confirm_add->Render(), text(" "), btn_cancel_add->Render()}),
          }) | border | color(Color::Blue)
      );
    }

    if (filtered_tasks.empty()) {
      task_elements.push_back(
          hcenter(vcenter(text("没有找到任务") | dim))
      );
    } else {
      task_elements.push_back(task_list_container->Render() | frame);
    }

    return vbox(task_elements) | frame | border;
  });

  screen.Loop(main_renderer);
  return 0;
}
