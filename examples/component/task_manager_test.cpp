// Copyright 2024 FTXUI Task Manager Test
// Unit tests for task manager core functionality (search, filter, batch operations)
#include <algorithm>
#include <string>
#include <vector>
#include <iostream>
#include <cassert>

// Include the task manager logic (duplicated for standalone test)
enum class TaskStatus { Pending, Completed };

struct TaskItem {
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

  std::vector<TaskItem*> GetFilteredTasks() {
    std::vector<TaskItem*> result;
    FilterType filter = current_filter();
    for (auto& task : tasks_) {
      if (filter == FilterType::Pending && task.status != TaskStatus::Pending) {
        continue;
      }
      if (filter == FilterType::Completed && task.status != TaskStatus::Completed) {
        continue;
      }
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

  void ToggleTaskSelection(int id) {
    for (auto& task : tasks_) {
      if (task.id == id) {
        task.selected = !task.selected;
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
  std::vector<TaskItem> tasks_;
  int next_id_;
  std::string search_query_;
  int filter_selected_ = 0;
  std::vector<std::string> filter_options_;
};

void test_initial_state() {
  std::cout << "Test: Initial state..." << std::endl;
  TaskManager tm;
  auto tasks = tm.GetFilteredTasks();
  
  assert(tasks.size() == 8);  // All 8 initial tasks
  std::cout << "  - Total tasks: " << tasks.size() << " (expected: 8)" << std::endl;
  
  int pending = 0, completed = 0;
  for (auto* t : tasks) {
    if (t->status == TaskStatus::Pending) pending++;
    else completed++;
  }
  assert(pending == 5);
  assert(completed == 3);
  std::cout << "  - Pending: " << pending << " (expected: 5)" << std::endl;
  std::cout << "  - Completed: " << completed << " (expected: 3)" << std::endl;
  std::cout << "  PASSED" << std::endl;
}

void test_search() {
  std::cout << "Test: Search functionality..." << std::endl;
  TaskManager tm;
  
  // Search by title - "项目" matches "完成项目文档"
  tm.search_query() = "项目";
  auto tasks = tm.GetFilteredTasks();
  assert(tasks.size() == 1);  // "完成项目文档"
  std::cout << "  - Search '项目': " << tasks.size() << " (expected: 1)" << std::endl;
  
  // Search by title - "完成" matches "完成项目文档"
  tm.search_query() = "完成";
  tasks = tm.GetFilteredTasks();
  assert(tasks.size() == 1);  // "完成项目文档"
  std::cout << "  - Search '完成': " << tasks.size() << " (expected: 1)" << std::endl;
  
  // Search by title - "数据库" matches "优化数据库查询" and "备份数据库"
  tm.search_query() = "数据库";
  tasks = tm.GetFilteredTasks();
  assert(tasks.size() == 2);  // "优化数据库查询" and "备份数据库"
  std::cout << "  - Search '数据库': " << tasks.size() << " (expected: 2)" << std::endl;
  
  // Search by description
  tm.search_query() = "登录";
  tasks = tm.GetFilteredTasks();
  assert(tasks.size() == 1);  // "修复登录bug"
  std::cout << "  - Search '登录': " << tasks.size() << " (expected: 1)" << std::endl;
  
  // Search not found
  tm.search_query() = "不存在的任务";
  tasks = tm.GetFilteredTasks();
  assert(tasks.size() == 0);
  std::cout << "  - Search '不存在的任务': " << tasks.size() << " (expected: 0)" << std::endl;
  
  // Clear search
  tm.search_query() = "";
  tasks = tm.GetFilteredTasks();
  assert(tasks.size() == 8);
  std::cout << "  - Clear search: " << tasks.size() << " (expected: 8)" << std::endl;
  std::cout << "  PASSED" << std::endl;
}

void test_filter() {
  std::cout << "Test: Filter functionality..." << std::endl;
  TaskManager tm;
  
  // Filter: All (default)
  tm.filter_selected() = 0;
  auto tasks = tm.GetFilteredTasks();
  assert(tasks.size() == 8);
  std::cout << "  - Filter All: " << tasks.size() << " (expected: 8)" << std::endl;
  
  // Filter: Pending
  tm.filter_selected() = 1;
  tasks = tm.GetFilteredTasks();
  assert(tasks.size() == 5);
  std::cout << "  - Filter Pending: " << tasks.size() << " (expected: 5)" << std::endl;
  
  // Filter: Completed
  tm.filter_selected() = 2;
  tasks = tm.GetFilteredTasks();
  assert(tasks.size() == 3);
  std::cout << "  - Filter Completed: " << tasks.size() << " (expected: 3)" << std::endl;
  std::cout << "  PASSED" << std::endl;
}

void test_search_and_filter_combined() {
  std::cout << "Test: Search + Filter combined..." << std::endl;
  TaskManager tm;
  
  // Search + Pending filter
  tm.search_query() = "完成";
  tm.filter_selected() = 1;  // Pending
  auto tasks = tm.GetFilteredTasks();
  assert(tasks.size() == 1);  // Only "完成项目文档" (pending)
  std::cout << "  - Search '完成' + Pending: " << tasks.size() << " (expected: 1)" << std::endl;
  
  // Search + Completed filter - "完成" doesn't match any completed tasks
  // Let's search for "bug" which is in "修复登录bug" (completed)
  tm.search_query() = "bug";
  tm.filter_selected() = 2;  // Completed
  tasks = tm.GetFilteredTasks();
  assert(tasks.size() == 1);  // "修复登录bug" (completed)
  std::cout << "  - Search 'bug' + Completed: " << tasks.size() << " (expected: 1)" << std::endl;
  std::cout << "  PASSED" << std::endl;
}

void test_toggle_status() {
  std::cout << "Test: Toggle task status..." << std::endl;
  TaskManager tm;
  
  // Toggle task 1 from Pending to Completed
  tm.ToggleTaskStatus(1);
  auto tasks = tm.GetFilteredTasks();
  int completed = 0;
  for (auto* t : tasks) {
    if (t->status == TaskStatus::Completed) completed++;
  }
  assert(completed == 4);  // Was 3, now 4
  std::cout << "  - After toggle: " << completed << " completed (expected: 4)" << std::endl;
  
  // Toggle back
  tm.ToggleTaskStatus(1);
  tasks = tm.GetFilteredTasks();
  completed = 0;
  for (auto* t : tasks) {
    if (t->status == TaskStatus::Completed) completed++;
  }
  assert(completed == 3);
  std::cout << "  - After toggle back: " << completed << " completed (expected: 3)" << std::endl;
  std::cout << "  PASSED" << std::endl;
}

void test_batch_complete() {
  std::cout << "Test: Batch complete..." << std::endl;
  TaskManager tm;
  
  // Select multiple pending tasks
  tm.ToggleTaskSelection(1);  // Pending
  tm.ToggleTaskSelection(3);  // Pending
  tm.ToggleTaskSelection(4);  // Pending
  
  int selected = tm.GetSelectedPendingCount();
  assert(selected == 3);
  std::cout << "  - Selected pending: " << selected << " (expected: 3)" << std::endl;
  
  // Batch complete
  tm.BatchCompleteSelected();
  
  // Verify all selected are now completed
  tm.filter_selected() = 2;  // Completed
  auto tasks = tm.GetFilteredTasks();
  assert(tasks.size() == 6);  // Was 3, now 3 more completed = 6
  std::cout << "  - After batch complete: " << tasks.size() << " completed (expected: 6)" << std::endl;
  
  // Verify selections are cleared
  assert(tm.GetSelectedPendingCount() == 0);
  std::cout << "  - Selected after batch: " << tm.GetSelectedPendingCount() << " (expected: 0)" << std::endl;
  std::cout << "  PASSED" << std::endl;
}

void test_add_task() {
  std::cout << "Test: Add new task..." << std::endl;
  TaskManager tm;
  
  int initial_count = tm.GetFilteredTasks().size();
  tm.AddTask("新任务", "测试描述");
  int new_count = tm.GetFilteredTasks().size();
  
  assert(new_count == initial_count + 1);
  std::cout << "  - After add: " << new_count << " tasks (expected: " << initial_count + 1 << ")" << std::endl;
  
  // Verify the new task is pending
  tm.filter_selected() = 1;  // Pending
  auto tasks = tm.GetFilteredTasks();
  bool found = false;
  for (auto* t : tasks) {
    if (t->title == "新任务") {
      found = true;
      assert(t->status == TaskStatus::Pending);
      break;
    }
  }
  assert(found);
  std::cout << "  - New task is pending: OK" << std::endl;
  std::cout << "  PASSED" << std::endl;
}

int main() {
  std::cout << "======================================" << std::endl;
  std::cout << "   FTXUI Task Manager Unit Tests    " << std::endl;
  std::cout << "======================================" << std::endl;
  std::cout << std::endl;
  
  test_initial_state();
  std::cout << std::endl;
  
  test_search();
  std::cout << std::endl;
  
  test_filter();
  std::cout << std::endl;
  
  test_search_and_filter_combined();
  std::cout << std::endl;
  
  test_toggle_status();
  std::cout << std::endl;
  
  test_batch_complete();
  std::cout << std::endl;
  
  test_add_task();
  std::cout << std::endl;
  
  std::cout << "======================================" << std::endl;
  std::cout << "   All tests PASSED!                 " << std::endl;
  std::cout << "======================================" << std::endl;
  
  return 0;
}
