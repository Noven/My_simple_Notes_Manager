#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <chrono>
#include <nlohmann/json.hpp>
#include <optional>
#include <algorithm>

#include <QApplication>
#include <QWidget>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QInputDialog>
#include <QListWidgetItem>
#include <QLineEdit>
#include <QTextEdit>
#include <QMessageBox>
#include <QDialog>
#include <QLabel>
#include <QDialogButtonBox>
#include <QString>
#include <sstream>
#include <iomanip>


using json = nlohmann::json;

class Note {
private:
    int id_;
    std::string title_;
    std::string content_;
    std::string created_;

public:
    Note(int id, std::string title, std::string content) {
        id_ = id;
        title_ = title;
        content_ = content;

        auto now = std::chrono::system_clock::now();
        std::time_t time_now = std::chrono::system_clock::to_time_t(now);

        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_now), "%d-%m-%Y %H:%M:%S");
        created_ = ss.str();

        // created_ = std::ctime(&time_now);
        // if (!created_.empty() && created_.back() == '\n') {
        //     created_.pop_back();
        // }
    }

    Note(int id, std::string title, std::string content, std::string created)
        : id_(id), title_(title), content_(content), created_(created) {}

    void set_content(const std::string& new_content ) {
        content_ = new_content;
    }
    void set_title(const std::string& new_title) {
        title_ = new_title;
    }


    int get_id() const {
        return id_;
    }
    std::string get_title() const {
        return title_;
    }
    std::string get_content() const {
        return content_;
    }
    std::string get_date() const {
        return created_;
    }


    void show() const {
        std::cout << "ID: " << id_ << "\n"
                  << "Title: " << title_ << "\n"
                  << "Created: " << created_ << "\n"
                  << "Content:\n" << content_ << "\n"
                  << "-----------------\n";
    }
};



class NotesManager {
private:
    std::vector<Note> notes_;
    int next_id_ = 1;
    std::string storage_filename_;

public:
    NotesManager(std::string storage_filename = "notes.json") : storage_filename_(std::move(storage_filename)) {}

    int add_note(const std::string& title, const std::string& content) {
        int id = next_id_++;
        std::string final_title = title;

        if (final_title.empty()) {
            if (!content.empty()) {
                QString q_content = QString::fromStdString(content);
                QString q_title = q_content.toLower().left(50);

                final_title = q_title.toStdString();

                if (q_content.length() > 50) {
                    final_title += "...";
                }
            } else {
                final_title = "(Untitled)";
            }
        }

        Note n{id, final_title, content};
        notes_.push_back(std::move(n));

        return id;
    }

    Note* find_note(int id) {
        auto it = std::find_if(notes_.begin(), notes_.end(),
                                            [id](const Note& n){ return n.get_id() == id; });
        if (it == notes_.end()) return nullptr;

        return &(*it);
    }


    bool remove_note(int id) {
        auto it = std::find_if(notes_.begin(), notes_.end(),
                                            [id](const Note& n){ return n.get_id() == id; });
        if (it == notes_.end()) return false;
        notes_.erase(it);

        return true;
    }

    bool edit_note(int id, std::optional<std::string> new_title, std::optional<std::string> new_content) {
        Note* n = find_note(id);
        if (!n) return false;

        std::string final_content = new_content.value_or(n->get_content());
        std::string final_title = new_title.value_or(n->get_title());


        if (final_title.empty()) {
            if (!final_content.empty()) {
                QString q_content = QString::fromStdString(final_content);
                QString q_title = q_content.left(50);

                final_title = q_title.toStdString();

                if (q_content.length() > 50) {
                    final_title += "...";
                }
            } else {
                final_title = "(Untitled)";
            }
        }

        n->set_title(final_title);
        n->set_content(final_content);

        return true;
    }

    void show_notes() {
        if (notes_.empty()) return;

        for (const auto& n : notes_) {
            n.show();
        }
    }

    void save_to_file() {
        json j_notes = json::array();

        for (const auto& n : notes_) {
            json j;
            j["id"] = n.get_id();
            j["title"] = n.get_title();
            j["content"] = n.get_content();
            j["created"] = n.get_date();
            j_notes.push_back(j);
        }
        std::ofstream file("notes.json");
        if (file.is_open()) {
            file << std::setw(4) << j_notes << std::endl;
        }
    }

    void load_from_file() {
        std::ifstream file("notes.json");
        if (!file.is_open()) return;

        if (file.peek() == std::ifstream::traits_type::eof()) { return; }

        json j_notes;
        file >> j_notes;

        notes_.clear();
        for (const auto& j : j_notes) {
            if (j.contains("id") && j.contains("title") && j.contains("content") && j.contains("created")) {
                Note n(
                    j["id"].get<int>(),
                    j["title"].get<std::string>(),
                    j["content"].get<std::string>(),
                    j["created"].get<std::string>()
                );
                notes_.push_back(n);
            }
        }
        if (!notes_.empty()) {
            next_id_ = notes_.back().get_id() + 1;
        }
    }

    const std::vector<Note>& get_notes() const {
        return notes_;
    }

};

class AddNoteDialog : public QDialog {
    Q_OBJECT

private:
    QLineEdit* title_edit;
    QTextEdit* content_edit;

public:
    AddNoteDialog(QWidget* parent = nullptr) : QDialog(parent) {
        setWindowTitle("New Note");

        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->addWidget(new QLabel("Title:"));
        title_edit = new QLineEdit(this);
        layout->addWidget(title_edit);

        layout->addWidget(new QLabel("Content:"));
        content_edit = new QTextEdit(this);
        layout->addWidget(content_edit);

        QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }

    QString getTitle() const {
        return title_edit->text();
    }

    QString getContent() const {
        return content_edit->toPlainText();
    }
};

class EditNoteDialog : public QDialog {
    Q_OBJECT

private:
    QLineEdit* title_edit;
    QTextEdit* content_edit;

public:
    EditNoteDialog(const QString& title, const QString& content, QWidget* parent = nullptr) : QDialog(parent) {
        setWindowTitle("Edit Note");
        resize(640, 480);

        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->addWidget(new QLabel("Title:"));
        title_edit = new QLineEdit(this);
        title_edit->setText(title);
        layout->addWidget(title_edit);

        layout->addWidget(new QLabel("Content:"));
        content_edit = new QTextEdit(this);
        content_edit->setText(content);
        layout->addWidget(content_edit);

        QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);

        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    }
    QString getTitle() const { return title_edit->text(); }
    QString getContent() const { return content_edit->toPlainText(); }

};



int main(int argc, char* argv[]) {

    QApplication app(argc, argv);

    NotesManager manager("notes.json");
    manager.load_from_file();

    QWidget window;
    window.resize(900, 600);
    window.setWindowTitle("my Notes Manager 📝");

    QListWidget* list = new QListWidget(&window);
    QPushButton* btn_add = new QPushButton("Add Note", &window);
    QPushButton* btn_delete = new QPushButton("Delete Note", &window);

    QHBoxLayout* btn_layout = new QHBoxLayout;
    btn_layout->addWidget(btn_add);
    btn_layout->addWidget(btn_delete);
    btn_layout->addStretch();

    QVBoxLayout* main_layout = new QVBoxLayout;
    main_layout->addLayout(btn_layout);
    main_layout->addWidget(list);
    window.setLayout(main_layout);

    auto refresh_list = [&list, &manager]() {
        list->clear();
        for (const auto& n : manager.get_notes()) {
            QListWidgetItem* item = new QListWidgetItem(QString::fromStdString(n.get_title()));
            item->setData(Qt::UserRole, n.get_id());
            list->addItem(item);

        }
    };

    refresh_list();

    QObject::connect(btn_add, &QPushButton::clicked, [&]() {
        AddNoteDialog dlg(&window);
        if (dlg.exec() == QDialog::Accepted) {
            QString title = dlg.getTitle();
            QString content = dlg.getContent();

            int new_id = manager.add_note(title.toStdString(), content.toStdString());
            refresh_list();

            for (int i = 0; i < list->count(); ++i) {
                if (list->item(i)->data(Qt::UserRole).toInt() == new_id) {
                    list->setCurrentRow(i);
                    break;
                }
            }
        }
    });

    QObject::connect(btn_delete, &QPushButton::clicked, [&]() {
        QListWidgetItem* cur = list->currentItem();
        if (!cur) return;

        QMessageBox::StandardButton reply;
        reply = QMessageBox::question(&window, "Confirm Delete", "Are you sure you want to delete this note?",
                                        QMessageBox::Yes | QMessageBox::No);
        if (reply == QMessageBox::No) return;

        int id = cur->data(Qt::UserRole).toInt();
        if (manager.remove_note(id)) {
            delete list->takeItem(list->row(cur));
        } else {
            QMessageBox::warning(&window, "Error", "Failed to remove note!");
        }
    });

    QObject::connect(list, &QListWidget::itemDoubleClicked, [&](QListWidgetItem* item) {
        int id = item->data(Qt::UserRole).toInt();
        Note* n = manager.find_note(id);
        if (!n) return;

        EditNoteDialog dlg(
            QString::fromStdString(n->get_title()),
            QString::fromStdString(n->get_content()),
            &window
        );

        if (dlg.exec() == QDialog::Accepted) {
            QString new_title = dlg.getTitle();
            QString new_content = dlg.getContent();


            if (manager.edit_note(id, new_title.toStdString(), new_content.toStdString())) {
                refresh_list();
            } else {
                QMessageBox::warning(&window, "Error", "Failed to edit note!");
            }
        }
    });

    QObject::connect(&app, &QApplication::aboutToQuit, [&]() {
        manager.save_to_file();
    });

    window.show();
    return app.exec();
}

#include "main.moc"