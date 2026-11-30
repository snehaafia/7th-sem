#include <iostream>
#include <string>
#include <vector>
#include <stack>
#include <set>
#include <map>

using namespace std;

struct Transition {
    int from;
    int to;
    char symbol;
};

struct NFAFragment {
    int start;
    int accept;
};

struct NFA {
    int start;
    int accept;
    int numStates;
    vector<Transition> transitions;
};

bool isOperand(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

int precedence(char op) {
    if (op == '*') return 3;
    if (op == '.') return 2;
    if (op == '|') return 1;
    return 0;
}

string insertConcatenation(const string& regex) {
    string result;
    int n = static_cast<int>(regex.size());

    for (int i = 0; i < n; ++i) {
        char c1 = regex[i];
        result.push_back(c1);

        if (i + 1 < n) {
            char c2 = regex[i + 1];
            bool c1CanEndExpr = isOperand(c1) || c1 == '*' || c1 == ')';
            bool c2CanStartExpr = isOperand(c2) || c2 == '(';

            if (c1CanEndExpr && c2CanStartExpr) {
                result.push_back('.');
            }
        }
    }
    return result;
}

string infixToPostfix(const string& expr) {
    string postfix;
    stack<char> ops;

    for (char c : expr) {
        if (isOperand(c)) {
            postfix.push_back(c);
        } else if (c == '(') {
            ops.push(c);
        } else if (c == ')') {
            while (!ops.empty() && ops.top() != '(') {
                postfix.push_back(ops.top());
                ops.pop();
            }
            if (!ops.empty() && ops.top() == '(') {
                ops.pop();
            }
        } else {
            while (!ops.empty() && ops.top() != '(' && precedence(ops.top()) >= precedence(c)) {
                postfix.push_back(ops.top());
                ops.pop();
            }
            ops.push(c);
        }
    }

    while (!ops.empty()) {
        if (ops.top() != '(') {
            postfix.push_back(ops.top());
        }
        ops.pop();
    }

    return postfix;
}

NFA buildNFAFromPostfix(const string& postfix) {
    int nextState = 0;
    vector<Transition> transitions;
    stack<NFAFragment> fragStack;

    for (char c : postfix) {
        if (isOperand(c)) {
            int s = nextState++;
            int a = nextState++;
            transitions.push_back({s, a, c});
            fragStack.push({s, a});
        } else if (c == '.') {
            NFAFragment right = fragStack.top(); fragStack.pop();
            NFAFragment left = fragStack.top(); fragStack.pop();

            transitions.push_back({left.accept, right.start, '\0'});
            fragStack.push({left.start, right.accept});
        } else if (c == '|') {
            NFAFragment right = fragStack.top(); fragStack.pop();
            NFAFragment left = fragStack.top(); fragStack.pop();

            int s = nextState++;
            int a = nextState++;

            transitions.push_back({s, left.start, '\0'});
            transitions.push_back({s, right.start, '\0'});
            transitions.push_back({left.accept, a, '\0'});
            transitions.push_back({right.accept, a, '\0'});

            fragStack.push({s, a});
        } else if (c == '*') {
            NFAFragment inner = fragStack.top(); fragStack.pop();

            int s = nextState++;
            int a = nextState++;

            transitions.push_back({s, inner.start, '\0'});
            transitions.push_back({s, a, '\0'});
            transitions.push_back({inner.accept, inner.start, '\0'});
            transitions.push_back({inner.accept, a, '\0'});

            fragStack.push({s, a});
        }
    }

    NFA nfa;
    if (!fragStack.empty()) {
        NFAFragment finalFrag = fragStack.top();
        nfa.start = finalFrag.start;
        nfa.accept = finalFrag.accept;
    } else {
        nfa.start = 0;
        nfa.accept = 0;
    }
    nfa.numStates = nextState;
    nfa.transitions = transitions;
    return nfa;
}

void printNFA(const NFA& nfa) {
    cout << "\n--- NFA Details ---\n";
    cout << "Start State: " << nfa.start << "\n";
    cout << "Accept State: " << nfa.accept << "\n";
    cout << "Transitions:\n";
    for (const auto& t : nfa.transitions) {
        string sym = (t.symbol == '\0') ? "epsilon" : string(1, t.symbol);
        cout << "  q" << t.from << " --(" << sym << ")--> q" << t.to << "\n";
    }
    cout << "-------------------\n";
}

set<int> epsilonClosure(const NFA& nfa, const set<int>& states) {
    set<int> closure = states;
    stack<int> st;

    for (int s : states) {
        st.push(s);
    }

    while (!st.empty()) {
        int curr = st.top();
        st.pop();

        for (const auto& t : nfa.transitions) {
            if (t.from == curr && t.symbol == '\0') {
                if (closure.find(t.to) == closure.end()) {
                    closure.insert(t.to);
                    st.push(t.to);
                }
            }
        }
    }
    return closure;
}

bool simulateNFA(const NFA& nfa, const string& input) {
    set<int> currentStates = epsilonClosure(nfa, {nfa.start});

    if (input != "-") {
        for (char ch : input) {
            set<int> nextStates;
            for (int state : currentStates) {
                for (const auto& t : nfa.transitions) {
                    if (t.from == state && t.symbol == ch) {
                        nextStates.insert(t.to);
                    }
                }
            }
            currentStates = epsilonClosure(nfa, nextStates);
            if (currentStates.empty()) {
                break;
            }
        }
    }

    return currentStates.find(nfa.accept) != currentStates.end();
}

void processTestStrings(const NFA& nfa) {
    string testStr;
    cout << "\nEnter test strings one by one ('-' for empty string, 'exit' to stop):\n";
    while (cin >> testStr) {
        if (testStr == "exit") {
            break;
        }
        if (simulateNFA(nfa, testStr)) {
            cout << "ACCEPTED\n";
        } else {
            cout << "REJECTED\n";
        }
    }
}

int main() {
    string regex;
    cout << "Enter regular expression: ";
    if (!(cin >> regex)) {
        return 0;
    }

    string withConcat = insertConcatenation(regex);
    string postfix = infixToPostfix(withConcat);
    cout << "Postfix expression: " << postfix << "\n";

    NFA nfa = buildNFAFromPostfix(postfix);
    printNFA(nfa);
    processTestStrings(nfa);

    return 0;
}
