#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <memory>
#include <cmath>
#include <cstdlib>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

struct Ingredient {
    string name;
    double amount;
    string unit;
};

string toLower(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.size(); i++) {
        unsigned char a = r[i];
        if (a >= 'A' && a <= 'Z') {
            r[i] = (char)(a + 32);
        } else if (a == 0xD0 && i + 1 < r.size()) {
            unsigned char b = r[i + 1];
            if (b >= 0x90 && b <= 0x9F) {
                r[i + 1] = (char)(b + 0x20);
            } else if (b >= 0xA0 && b <= 0xAF) {
                r[i] = '\xD1';
                r[i + 1] = (char)(b - 0x20);
            } else if (b == 0x81) {
                r[i] = '\xD1';
                r[i + 1] = '\x91';
            }
            i++;
        }
    }
    return r;
}

class Recipe {
protected:
    string title;
    int servings;
    int minutes;
    vector<Ingredient> ingredients;
    vector<string> steps;

public:
    Recipe(const string& t, int s, int m) : title(t), servings(s), minutes(m) {}
    virtual ~Recipe() {}

    virtual string category() const = 0;
    virtual string detail() const = 0;
    virtual string detailValue() const = 0;

    string getTitle() const { return title; }
    int getServings() const { return servings; }
    int getMinutes() const { return minutes; }
    int ingredientCount() const { return (int)ingredients.size(); }

    void addIngredient(const string& name, double amount, const string& unit) {
        ingredients.push_back({ name, amount, unit });
    }

    void addStep(const string& text) {
        steps.push_back(text);
    }

    int countMatches(const vector<string>& products) const {
        int found = 0;
        for (const Ingredient& item : ingredients) {
            for (const string& p : products) {
                if (toLower(item.name).find(toLower(p)) != string::npos) {
                    found++;
                    break;
                }
            }
        }
        return found;
    }

    void print(int portions) const {
        double k = (double)portions / servings;
        cout << "\n" << title << " (" << category() << ")\n";
        cout << detail() << "\n";
        cout << "Время: " << minutes << " мин, порций: " << portions << "\n";
        cout << "Ингредиенты:\n";
        for (const Ingredient& item : ingredients) {
            double amount = round(item.amount * k * 100) / 100;
            cout << "  - " << item.name << ": " << amount << " " << item.unit << "\n";
        }
        cout << "Приготовление:\n";
        for (size_t i = 0; i < steps.size(); i++)
            cout << "  " << i + 1 << ") " << steps[i] << "\n";
    }

    void save(ostream& out) const {
        out << category() << "\n" << title << "\n" << servings << "\n"
            << minutes << "\n" << detailValue() << "\n";
        out << ingredients.size() << "\n";
        for (const Ingredient& item : ingredients)
            out << item.name << ";" << item.amount << ";" << item.unit << "\n";
        out << steps.size() << "\n";
        for (const string& s : steps)
            out << s << "\n";
    }
};

class MainDish : public Recipe {
    string kind;
public:
    MainDish(const string& t, int s, int m, const string& k) : Recipe(t, s, m), kind(k) {}
    string category() const override { return "Основное блюдо"; }
    string detail() const override { return "Вид блюда: " + kind; }
    string detailValue() const override { return kind; }
};

class Dessert : public Recipe {
    int temperature;
public:
    Dessert(const string& t, int s, int m, int temp) : Recipe(t, s, m), temperature(temp) {}
    string category() const override { return "Десерт"; }
    string detail() const override {
        if (temperature == 0) return "Без выпечки";
        return "Температура духовки: " + to_string(temperature) + " градусов";
    }
    string detailValue() const override { return to_string(temperature); }
};

class Drink : public Recipe {
    bool hot;
public:
    Drink(const string& t, int s, int m, bool h) : Recipe(t, s, m), hot(h) {}
    string category() const override { return "Напиток"; }
    string detail() const override { return hot ? "Подавать горячим" : "Подавать холодным"; }
    string detailValue() const override { return hot ? "1" : "0"; }
};

unique_ptr<Recipe> createRecipe(const string& category, const string& title,
                                int servings, int minutes, const string& value) {
    if (category == "Основное блюдо")
        return make_unique<MainDish>(title, servings, minutes, value);
    if (category == "Десерт")
        return make_unique<Dessert>(title, servings, minutes, stoi(value));
    if (category == "Напиток")
        return make_unique<Drink>(title, servings, minutes, value == "1");
    return nullptr;
}

class RecipeBook {
    vector<unique_ptr<Recipe>> recipes;
    string fileName;

public:
    RecipeBook(const string& file) : fileName(file) {}

    int size() const { return (int)recipes.size(); }
    const Recipe& get(int i) const { return *recipes[i]; }

    void add(unique_ptr<Recipe> r) {
        recipes.push_back(move(r));
    }

    void remove(int i) {
        recipes.erase(recipes.begin() + i);
    }

    double averageTime() const {
        if (recipes.empty()) return 0;
        int sum = 0;
        for (const auto& r : recipes) sum += r->getMinutes();
        return (double)sum / recipes.size();
    }

    int countCategory(const string& category) const {
        int n = 0;
        for (const auto& r : recipes)
            if (r->category() == category) n++;
        return n;
    }

    bool save() const {
        ofstream out(fileName);
        if (!out) return false;
        for (const auto& r : recipes) r->save(out);
        return true;
    }

    bool load() {
        ifstream in(fileName);
        if (!in) return false;
        string category;
        try {
            while (getline(in, category)) {
                string title, servings, minutes, value, line;
                getline(in, title);
                getline(in, servings);
                getline(in, minutes);
                getline(in, value);
                auto r = createRecipe(category, title, stoi(servings), stoi(minutes), value);
                if (!r) break;
                getline(in, line);
                int count = stoi(line);
                for (int i = 0; i < count; i++) {
                    string name, amount, unit;
                    getline(in, line);
                    stringstream ss(line);
                    getline(ss, name, ';');
                    getline(ss, amount, ';');
                    getline(ss, unit, ';');
                    r->addIngredient(name, stod(amount), unit);
                }
                getline(in, line);
                count = stoi(line);
                for (int i = 0; i < count; i++) {
                    getline(in, line);
                    r->addStep(line);
                }
                add(move(r));
            }
        } catch (const exception&) {
            cout << "Файл с рецептами повреждён, загружена только часть.\n";
        }
        return true;
    }
};

string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) exit(0);
    return s;
}

string readText(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        if (!s.empty()) return s;
        cout << "Строка не должна быть пустой.\n";
    }
}

double readNumber(const string& prompt, double minV, double maxV) {
    while (true) {
        string s = readLine(prompt);
        for (char& c : s)
            if (c == ',') c = '.';
        try {
            size_t pos;
            double x = stod(s, &pos);
            if (pos == s.size() && x >= minV && x <= maxV) return x;
        } catch (const exception&) {
        }
        cout << "Введите число от " << minV << " до " << maxV << ".\n";
    }
}

int readInt(const string& prompt, int minV, int maxV) {
    while (true) {
        double x = readNumber(prompt, minV, maxV);
        if (x == floor(x)) return (int)x;
        cout << "Нужно целое число.\n";
    }
}

void addSamples(RecipeBook& book) {
    auto soup = make_unique<MainDish>("Борщ", 6, 90, "суп");
    soup->addIngredient("Говядина", 500, "г");
    soup->addIngredient("Свёкла", 2, "шт");
    soup->addIngredient("Капуста", 300, "г");
    soup->addIngredient("Картофель", 4, "шт");
    soup->addIngredient("Морковь", 1, "шт");
    soup->addStep("Сварить бульон из говядины");
    soup->addStep("Добавить картофель и капусту");
    soup->addStep("Обжарить свёклу с морковью и добавить в суп");
    soup->addStep("Варить ещё 15 минут");
    book.add(move(soup));

    auto cake = make_unique<Dessert>("Шарлотка", 8, 50, 180);
    cake->addIngredient("Яблоки", 4, "шт");
    cake->addIngredient("Яйца", 3, "шт");
    cake->addIngredient("Сахар", 200, "г");
    cake->addIngredient("Мука", 150, "г");
    cake->addStep("Взбить яйца с сахаром");
    cake->addStep("Добавить муку и перемешать");
    cake->addStep("Залить яблоки тестом и выпекать 35 минут");
    book.add(move(cake));

    auto tea = make_unique<Drink>("Чай с молоком", 2, 10, true);
    tea->addIngredient("Чёрный чай", 2, "ч.л.");
    tea->addIngredient("Вода", 300, "мл");
    tea->addIngredient("Молоко", 100, "мл");
    tea->addStep("Заварить чай кипятком на 5 минут");
    tea->addStep("Добавить горячее молоко");
    book.add(move(tea));
}

void printList(const RecipeBook& book) {
    if (book.size() == 0) cout << "Книга рецептов пуста.\n";
    for (int i = 0; i < book.size(); i++) {
        const Recipe& r = book.get(i);
        cout << i + 1 << ". " << r.getTitle() << " - " << r.category()
             << ", " << r.getMinutes() << " мин\n";
    }
}

void addRecipe(RecipeBook& book) {
    cout << "1 - основное блюдо, 2 - десерт, 3 - напиток\n";
    int type = readInt("Категория: ", 1, 3);
    string title = readText("Название: ");
    int servings = readInt("Количество порций: ", 1, 100);
    int minutes = readInt("Время приготовления, мин: ", 1, 1440);

    unique_ptr<Recipe> r;
    if (type == 1) {
        r = make_unique<MainDish>(title, servings, minutes, readText("Вид блюда (суп, салат, второе): "));
    } else if (type == 2) {
        r = make_unique<Dessert>(title, servings, minutes, readInt("Температура духовки (0 - без выпечки): ", 0, 300));
    } else {
        r = make_unique<Drink>(title, servings, minutes, readInt("Подавать горячим? (1 - да, 0 - нет): ", 0, 1) == 1);
    }

    int count = readInt("Сколько ингредиентов: ", 1, 50);
    for (int i = 0; i < count; i++) {
        string name = readText("Ингредиент " + to_string(i + 1) + ": ");
        double amount = readNumber("  Количество: ", 0.01, 100000);
        string unit = readText("  Единица измерения: ");
        for (char& c : name) if (c == ';') c = ',';
        for (char& c : unit) if (c == ';') c = ',';
        r->addIngredient(name, amount, unit);
    }

    cout << "Шаги приготовления (пустая строка - конец):\n";
    while (true) {
        string step = readLine("> ");
        if (step.empty()) break;
        r->addStep(step);
    }

    book.add(move(r));
    cout << (book.save() ? "Рецепт сохранён.\n" : "Не удалось сохранить файл.\n");
}

void openRecipe(const RecipeBook& book) {
    printList(book);
    if (book.size() == 0) return;
    const Recipe& r = book.get(readInt("Номер рецепта: ", 1, book.size()) - 1);
    cout << "В рецепте порций: " << r.getServings() << "\n";
    r.print(readInt("На сколько порций готовим: ", 1, 100));
}

void findByProducts(const RecipeBook& book) {
    string line = readText("Продукты через запятую: ");
    vector<string> products;
    stringstream ss(line);
    string p;
    while (getline(ss, p, ',')) {
        size_t a = p.find_first_not_of(' ');
        if (a == string::npos) continue;
        products.push_back(p.substr(a, p.find_last_not_of(' ') - a + 1));
    }

    bool found = false;
    for (int i = 0; i < book.size(); i++) {
        const Recipe& r = book.get(i);
        int m = r.countMatches(products);
        if (m == 0) continue;
        found = true;
        cout << i + 1 << ". " << r.getTitle() << ": есть " << m << " из "
             << r.ingredientCount() << " (" << round(100.0 * m / r.ingredientCount()) << "%)\n";
    }
    if (!found) cout << "Подходящих рецептов нет.\n";
}

void deleteRecipe(RecipeBook& book) {
    printList(book);
    if (book.size() == 0) return;
    int n = readInt("Номер рецепта для удаления (0 - отмена): ", 0, book.size());
    if (n == 0) return;
    book.remove(n - 1);
    cout << (book.save() ? "Рецепт удалён.\n" : "Не удалось сохранить файл.\n");
}

void showStatistics(const RecipeBook& book) {
    cout << "Всего рецептов: " << book.size() << "\n";
    for (const string& c : { "Основное блюдо", "Десерт", "Напиток" })
        cout << "  " << c << ": " << book.countCategory(c) << "\n";
    cout << "Среднее время приготовления: " << round(book.averageTime() * 10) / 10 << " мин\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    RecipeBook book("recipes.txt");
    if (!book.load()) {
        addSamples(book);
        book.save();
    }

    while (true) {
        cout << "\n--- КНИГА РЕЦЕПТОВ ---\n"
             << "1. Список рецептов\n"
             << "2. Открыть рецепт\n"
             << "3. Добавить рецепт\n"
             << "4. Подобрать по продуктам\n"
             << "5. Удалить рецепт\n"
             << "6. Статистика\n"
             << "0. Выход\n";
        int choice = readInt("Пункт меню: ", 0, 6);
        cout << "\n";
        if (choice == 0) break;
        if (choice == 1) printList(book);
        if (choice == 2) openRecipe(book);
        if (choice == 3) addRecipe(book);
        if (choice == 4) findByProducts(book);
        if (choice == 5) deleteRecipe(book);
        if (choice == 6) showStatistics(book);
    }
    cout << "Приятного аппетита!\n";
    return 0;
}
