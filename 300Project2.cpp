/**
 * ProjectTwo.cpp
 * ABCU Advising Assistance Program
 *
 * Reads course data from a CSV file into a Binary Search Tree (BST).
 * Provides a menu-driven interface for academic advisors to:
 *   1. Load course data from a file into the data structure
 *   2. Print an alphanumeric list of all CS/MATH courses
 *   3. Look up a specific course and its prerequisites
 *   9. Exit the program
 *
 * CSV format per line: courseNumber,courseTitle[,prereq1[,prereq2[,...]]]
 * Trailing commas and blank prerequisite fields are handled gracefully.
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <limits>

using namespace std;

// ============================================================
// Data Structures
// ============================================================

/**
 * Holds a single course: its number, title, and prerequisite course numbers
 */
struct Course {
    string courseNumber;          // ex. "CSCI300"
    string courseTitle;           // ex. "Introduction to Algorithms"
    vector<string> prerequisites; // prerequisite course numbers, ex. {"CSCI200","MATH201"}
};

/**
 * A node in the binary search tree.
 */
struct Node {
    Course course;
    Node* left;
    Node* right;

    Node(Course c) : course(c), left(nullptr), right(nullptr) {}
};

// ============================================================
// Binary Search Tree
// ============================================================

/**
 * BST storing course objects keyed on courseNumber (uppercase)
 * in-order traversal yields courses in alphanumeric order
 */
class BinarySearchTree {
private:
    Node* root;

    // recursively insert, returns updated subtree root
    Node* insertHelper(Node* node, Course course) {
        if (node == nullptr) {
            return new Node(course);
        }
        if (course.courseNumber < node->course.courseNumber) {
            node->left = insertHelper(node->left, course);
        } else if (course.courseNumber > node->course.courseNumber) {
            node->right = insertHelper(node->right, course);
        }
        // duplicate course numbers are ignored
        return node;
    }

    // in-order traversal, prints courseNumber and courseTitle
    void inOrderHelper(Node* node) const {
        if (node == nullptr) return;
        inOrderHelper(node->left);
        cout << node->course.courseNumber << ", "
             << node->course.courseTitle << endl;
        inOrderHelper(node->right);
    }

    // recursive search by courseNumber
    Node* searchHelper(Node* node, const string& courseNumber) const {
        if (node == nullptr) return nullptr;
        if (courseNumber == node->course.courseNumber) return node;
        if (courseNumber < node->course.courseNumber)
            return searchHelper(node->left, courseNumber);
        return searchHelper(node->right, courseNumber);
    }

    // post-order deletion to free all nodes
    void destroyHelper(Node* node) {
        if (node == nullptr) return;
        destroyHelper(node->left);
        destroyHelper(node->right);
        delete node;
    }

public:
    BinarySearchTree() : root(nullptr) {}
    ~BinarySearchTree() { destroyHelper(root); }

    // insert a course into the BST
    void insert(Course course) {
        root = insertHelper(root, course);
    }

    // print all courses alphanumerically (in-order traversal)
    void printInOrder() const {
        inOrderHelper(root);
    }

    // search for a course by its course number, returns nullptr if not found
    Node* search(const string& courseNumber) const {
        return searchHelper(root, courseNumber);
    }

    // returns true if no courses have been loaded
    bool isEmpty() const {
        return root == nullptr;
    }
};

// ============================================================
// Utility Functions
// ============================================================

/**
 * removes leading and trailing whitespace (spaces, tabs, carriage returns)
 */
string trim(const string& str) {
    size_t start = str.find_first_not_of(" \t\r\n");
    size_t end   = str.find_last_not_of(" \t\r\n");
    if (start == string::npos) return "";
    return str.substr(start, end - start + 1);
}

/**
 * converts a string to uppercase and returns it
 */
string toUpper(const string& str) {
    string result = str;
    transform(result.begin(), result.end(), result.begin(), ::toupper);
    return result;
}

/**
 * splits a single CSV line on commas, trims each token
 */
vector<string> splitCSV(const string& line) {
    vector<string> tokens;
    stringstream ss(line);
    string token;
    while (getline(ss, token, ',')) {
        tokens.push_back(trim(token));
    }
    return tokens;
}

// ============================================================
// File Loading
// ============================================================

/**
 * Reads the CSV file and inserts each course into the BST
 *
 * Pass 1: collect all course numbers for prerequisite validation
 * Pass 2: build Course objects and insert into the BST
 *
 * A line is skipped (with a warning) if it has fewer than 2 non-empty fields
 * A prerequisite that does not match any course number triggers a warning
 * but the course is still inserted
 *
 * @param fileName  path to the CSV input file
 * @param bst       the BST to populate
 * @return          true on success, false if the file could not be opened
 */
bool loadCourses(const string& fileName, BinarySearchTree& bst) {
    ifstream file(fileName);
    if (!file.is_open()) {
        cout << "Error: Could not open file \"" << fileName
             << "\". Please verify the file name and try again." << endl;
        return false;
    }

    // Pass 1: gather all valid course numbers for prerequisite validation
    vector<string> allNumbers;
    string line;
    while (getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;
        vector<string> tokens = splitCSV(line);
        if (!tokens.empty() && !tokens[0].empty()) {
            allNumbers.push_back(toUpper(tokens[0]));
        }
    }

    // rewind for second pass
    file.clear();
    file.seekg(0, ios::beg);

    int loaded = 0, skipped = 0;

    // Pass 2: build and insert Course objects
    while (getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;

        vector<string> tokens = splitCSV(line);

        // need at least a non-empty course number and a non-empty title
        if (tokens.size() < 2 || tokens[0].empty() || tokens[1].empty()) {
            cout << "Warning: Skipping malformed line: \"" << line << "\"" << endl;
            skipped++;
            continue;
        }

        Course course;
        course.courseNumber = toUpper(tokens[0]);
        course.courseTitle  = tokens[1];

        // fields at index 2+ are prerequisites, skip empty tokens (trailing commas)
        for (size_t i = 2; i < tokens.size(); i++) {
            string prereq = toUpper(tokens[i]);
            if (prereq.empty()) continue; // skip blank fields from trailing commas

            // warn if the prerequisite does not exist in the course list
            bool found = false;
            for (const string& num : allNumbers) {
                if (num == prereq) { found = true; break; }
            }
            if (!found) {
                cout << "Warning: Prerequisite \"" << prereq
                     << "\" for \"" << course.courseNumber
                     << "\" was not found in the course list." << endl;
            }
            course.prerequisites.push_back(prereq);
        }

        bst.insert(course);
        loaded++;
    }

    file.close();
    cout << "Data loaded successfully. " << loaded << " course(s) loaded.";
    if (skipped > 0) {
        cout << " (" << skipped << " line(s) skipped)";
    }
    cout << endl;
    return true;
}

// ============================================================
// Menu Actions
// ============================================================
 
/**
 * Option 1: Prompt the user for a file name and load it into the BST
 * @param bst The BinarySearchTree to populate
 */
void loadDataStructure(BinarySearchTree& bst) {
    string fileName;
    cout << "Enter the file name: ";
    cin >> fileName;
    cout << endl;
    loadCourses(fileName, bst);
    cout << endl;
}
 
/**
 * Option 2: Print all courses in alphanumeric order
 */
void printCourseList(const BinarySearchTree& bst) {
    if (bst.isEmpty()) {
        cout << "No data loaded. Please select option 1 to load the data structure first." << endl;
        cout << endl;
        return;
    }
    cout << "Here is a sample schedule:" << endl;
    cout << endl;
    bst.printInOrder();
    cout << endl;
}
 
/**
 * Option 3: Prompt for a course number and print its info and prerequisites
 *
 * Output matches sample program output:
 *   CSCI400, Large Software Development
 *   Prerequisites: CSCI301, CSCI350
 */
void printCourseInfo(const BinarySearchTree& bst) {
    if (bst.isEmpty()) {
        cout << "No data loaded. Please select option 1 to load the data structure first." << endl;
        cout << endl;
        return;
    }
 
    string input;
    cout << "What course do you want to know about? ";
    cin >> input;
    cout << endl;
 
    string courseNumber = toUpper(trim(input));
    Node* result = bst.search(courseNumber);
 
    if (result == nullptr) {
        cout << "Course \"" << courseNumber << "\" not found." << endl;
        cout << endl;
        return;
    }
 
    // print course number and title on first line
    cout << result->course.courseNumber << ", "
         << result->course.courseTitle << endl;
 
    // print prerequisites on second line (course numbers only, comma-space separated)
    if (result->course.prerequisites.empty()) {
        cout << "Prerequisites: None" << endl;
    } else {
        cout << "Prerequisites: ";
        for (size_t i = 0; i < result->course.prerequisites.size(); i++) {
            if (i > 0) cout << ", ";
            cout << result->course.prerequisites[i];
        }
        cout << endl;
    }
    cout << endl;
}
 
// ============================================================
// Main
// ============================================================
 
int main() {
    BinarySearchTree bst;
    int choice = 0;
 
    cout << "Welcome to the course planner." << endl;
    cout << endl;
 
    while (choice != 9) {
        // display menu
        cout << "  1. Load Data Structure." << endl;
        cout << "  2. Print Course List." << endl;
        cout << "  3. Print Course." << endl;
        cout << "  9. Exit" << endl;
        cout << endl;
        cout << "What would you like to do? ";
 
        // safely read integer input, handle non-integer gracefully
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << endl;
            cout << "That is not a valid option." << endl;
            cout << endl;
            continue;
        }
        cout << endl;
 
        switch (choice) {
            case 1:
                // prompt for file name and load courses into the BST
                loadDataStructure(bst);
                break;
 
            case 2:
                // print all courses sorted alphanumerically
                printCourseList(bst);
                break;
 
            case 3:
                // print title and prerequisites for a specific course
                printCourseInfo(bst);
                break;
 
            case 9:
                // exit the program
                cout << "Thank you for using the course planner!" << endl;
                break;
 
            default:
                // any unrecognized option
                cout << choice << " is not a valid option." << endl;
                cout << endl;
                break;
        }
    }
 
    return 0;
}