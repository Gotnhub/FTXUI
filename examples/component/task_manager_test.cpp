// Copyright 2024 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
// Test file for task_manager core functionality

#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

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

void TestSearch() {
  std::cout << "=== Test 1: Search Functionality ===" << std::endl;
  
  TodoList list;
  list.AddItem("Learn FTXUI library");
  list.AddItem("Implement task search feature");
  list.AddItem("Add status filter functionality");
  list.AddItem("Create batch complete feature");
  
  // Test: empty search shows all
  list.search_query_ = "";
  auto indices = list.GetFilteredIndices();
  assert(indices.size() == 4);
  std::cout << "  [PASS] Empty search shows all " << indices.size() << " items" << std::endl;
  
  // Test: search "feature" shows 2 items
  list.search_query_ = "feature";
  indices = list.GetFilteredIndices();
  assert(indices.size() == 2);
  std::cout << "  [PASS] Search 'feature' shows " << indices.size() << " items" << std::endl;
  
  // Test: search "FTXUI" shows 1 item
  list.search_query_ = "FTXUI";
  indices = list.GetFilteredIndices();
  assert(indices.size() == 1);
  std::cout << "  [PASS] Search 'FTXUI' shows " << indices.size() << " item" << std::endl;
  
  // Test: search non-existent shows 0 items
  list.search_query_ = "nonexistent";
  indices = list.GetFilteredIndices();
  assert(indices.size() == 0);
  std::cout << "  [PASS] Search 'nonexistent' shows " << indices.size() << " items" << std::endl;
  
  std::cout << "Test 1 PASSED!" << std::endl << std::endl;
}

void TestFilter() {
  std::cout << "=== Test 2: Status Filter Functionality ===" << std::endl;
  
  TodoList list;
  list.AddItem("Task 1");
  list.AddItem("Task 2");
  list.AddItem("Task 3");
  list.AddItem("Task 4");
  
  // Mark Task 1 and Task 3 as completed
  list.ToggleCompleted(0);
  list.ToggleCompleted(2);
  
  // Test: filter_state_ = 0 (All) shows all
  list.filter_state_ = 0;
  auto indices = list.GetFilteredIndices();
  assert(indices.size() == 4);
  std::cout << "  [PASS] Filter 'All Tasks' shows " << indices.size() << " items" << std::endl;
  
  // Test: filter_state_ = 1 (Active) shows 2 items
  list.filter_state_ = 1;
  indices = list.GetFilteredIndices();
  assert(indices.size() == 2);
  std::cout << "  [PASS] Filter 'Active Tasks' shows " << indices.size() << " items" << std::endl;
  
  // Test: filter_state_ = 2 (Completed) shows 2 items
  list.filter_state_ = 2;
  indices = list.GetFilteredIndices();
  assert(indices.size() == 2);
  std::cout << "  [PASS] Filter 'Completed Tasks' shows " << indices.size() << " items" << std::endl;
  
  std::cout << "Test 2 PASSED!" << std::endl << std::endl;
}

void TestSearchAndFilter() {
  std::cout << "=== Test 3: Search + Filter Combined ===" << std::endl;
  
  TodoList list;
  list.AddItem("Learn FTXUI feature");
  list.AddItem("Implement search feature");
  list.AddItem("Add filter functionality");
  list.AddItem("Create batch feature");
  
  // Mark first item as completed
  list.ToggleCompleted(0);
  
  // Test: search "feature" + filter Active shows 2 items
  list.search_query_ = "feature";
  list.filter_state_ = 1;  // Active
  auto indices = list.GetFilteredIndices();
  assert(indices.size() == 2);
  std::cout << "  [PASS] Search 'feature' + Filter 'Active' shows " << indices.size() << " items" << std::endl;
  
  // Test: search "feature" + filter Completed shows 1 item
  list.filter_state_ = 2;  // Completed
  indices = list.GetFilteredIndices();
  assert(indices.size() == 1);
  std::cout << "  [PASS] Search 'feature' + Filter 'Completed' shows " << indices.size() << " item" << std::endl;
  
  std::cout << "Test 3 PASSED!" << std::endl << std::endl;
}

void TestBatchComplete() {
  std::cout << "=== Test 4: Batch Complete Functionality ===" << std::endl;
  
  TodoList list;
  list.AddItem("Task 1");
  list.AddItem("Task 2");
  list.AddItem("Task 3");
  list.AddItem("Task 4");
  
  // Select Task 1, 2, 3
  list.ToggleSelected(0);
  list.ToggleSelected(1);
  list.ToggleSelected(2);
  
  assert(list.GetSelectedCount() == 3);
  std::cout << "  [PASS] Selected " << list.GetSelectedCount() << " items" << std::endl;
  
  // Batch complete
  list.BatchComplete();
  
  assert(list.GetCompletedCount() == 3);
  std::cout << "  [PASS] After batch complete, " << list.GetCompletedCount() << " items completed" << std::endl;
  
  assert(list.GetSelectedCount() == 0);
  std::cout << "  [PASS] After batch complete, selection cleared" << std::endl;
  
  // Verify Task 4 is still not completed
  assert(list.items_[3].completed == false);
  std::cout << "  [PASS] Unselected item remains incomplete" << std::endl;
  
  std::cout << "Test 4 PASSED!" << std::endl << std::endl;
}

void TestSelectAllDeselectAll() {
  std::cout << "=== Test 5: Select All / Deselect All ===" << std::endl;
  
  TodoList list;
  list.AddItem("Task 1");
  list.AddItem("Task 2");
  list.AddItem("Task 3");
  
  // Select all
  list.SelectAll();
  assert(list.GetSelectedCount() == 3);
  std::cout << "  [PASS] Select All selected " << list.GetSelectedCount() << " items" << std::endl;
  
  // Deselect all
  list.DeselectAll();
  assert(list.GetSelectedCount() == 0);
  std::cout << "  [PASS] Deselect All cleared selection" << std::endl;
  
  std::cout << "Test 5 PASSED!" << std::endl << std::endl;
}

int main() {
  std::cout << std::endl;
  std::cout << "========================================" << std::endl;
  std::cout << "   Task Manager Functionality Tests     " << std::endl;
  std::cout << "========================================" << std::endl << std::endl;
  
  TestSearch();
  TestFilter();
  TestSearchAndFilter();
  TestBatchComplete();
  TestSelectAllDeselectAll();
  
  std::cout << "========================================" << std::endl;
  std::cout << "   ALL TESTS PASSED!                    " << std::endl;
  std::cout << "========================================" << std::endl;
  
  return 0;
}
