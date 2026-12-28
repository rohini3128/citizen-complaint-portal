
#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QTextEdit>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QMessageBox>
#include <QStackedWidget>
#include <QGroupBox>
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCryptographicHash>
#include <QAbstractItemView>
#include <QStatusBar>
#include <QSizePolicy>
#include <QCompleter>
#include <QMap>
#include <QStringList>
#include <QList>
#include <utility>

// ==========================================
// USER CLASS - ABSTRACTION
// ==========================================

class User {
private:
    QString username;
    QString fullName;

public:
    User(const QString &name, const QString &user)
        : username(user), fullName(name) {}

    virtual ~User() = default;

    QString getUsername() const { return username; }
    QString getFullName() const { return fullName; }

    virtual QString role() const = 0;
};

// ==========================================
// CITIZEN CLASS - INHERITANCE
// ==========================================

class Citizen : public User {
public:
    Citizen(const QString &name, const QString &user)
        : User(name, user) {}

    QString role() const override {
        return "Citizen";
    }
};

// ==========================================
// ADMIN CLASS - INHERITANCE
// ==========================================

class Admin : public User {
public:
    Admin() : User("Resolve Hub Administrator", "admin") {}

    QString role() const override {
        return "Administrator";
    }
};

// ==========================================
// COMPLAINT CLASS - ENCAPSULATION
// ==========================================

class Complaint {
private:
    QString id;
    QString citizenUsername;
    QString category;
    QString location;
    QString city;
    QString state;
    QString description;
    QString status;
    QString priority;
    QString department;
    QString createdAt;
    QString updatedAt;

public:
    Complaint() = default;

    Complaint(QString complaintId,
              QString username,
              QString complaintCategory,
              QString complaintLocation,
              QString complaintCity,
              QString complaintState,
              QString complaintDescription)

        : id(std::move(complaintId)),
          citizenUsername(std::move(username)),
          category(std::move(complaintCategory)),
          location(std::move(complaintLocation)),
          city(std::move(complaintCity)),
          state(std::move(complaintState)),
          description(std::move(complaintDescription)),
          status("Pending"),
          priority("Medium"),
          department("Unassigned"),
          createdAt(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm")),
          updatedAt(createdAt) {}

    QString getId() const { return id; }
    QString getCitizenUsername() const { return citizenUsername; }
    QString getCategory() const { return category; }
    QString getLocation() const { return location; }
    QString getCity() const { return city; }
    QString getState() const { return state; }
    QString getDescription() const { return description; }
    QString getStatus() const { return status; }
    QString getPriority() const { return priority; }
    QString getDepartment() const { return department; }
    QString getCreatedAt() const { return createdAt; }
    QString getUpdatedAt() const { return updatedAt; }

    void setStatus(const QString &value) {
        status = value;
        updatedAt = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm");
    }

    void setPriority(const QString &value) {
        priority = value;
        updatedAt = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm");
    }

    void setDepartment(const QString &value) {
        department = value;
        updatedAt = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm");
    }

    QJsonObject toJson() const {
        QJsonObject o;

        o["id"] = id;
        o["citizenUsername"] = citizenUsername;
        o["category"] = category;
        o["location"] = location;
        o["city"] = city;
        o["state"] = state;
        o["description"] = description;
        o["status"] = status;
        o["priority"] = priority;
        o["department"] = department;
        o["createdAt"] = createdAt;
        o["updatedAt"] = updatedAt;

        return o;
    }

    static Complaint fromJson(const QJsonObject &o) {
        Complaint c;

        c.id = o["id"].toString();
        c.citizenUsername = o["citizenUsername"].toString();
        c.category = o["category"].toString();
        c.location = o["location"].toString();

        // Older complaints may not have city and state.
        c.city = o["city"].toString();
        c.state = o["state"].toString();

        c.description = o["description"].toString();
        c.status = o["status"].toString("Pending");
        c.priority = o["priority"].toString("Medium");
        c.department = o["department"].toString("Unassigned");
        c.createdAt = o["createdAt"].toString();
        c.updatedAt = o["updatedAt"].toString();

        return c;
    }
};

// ==========================================
// DATA STORE CLASS - JSON FILE MANAGEMENT
// ==========================================

class DataStore {
private:
    static QString dataFolder() {
        const QString folder = QDir::currentPath() + "/data";
        QDir().mkpath(folder);
        return folder;
    }

    static QString usersPath() {
        return dataFolder() + "/users.json";
    }

    static QString complaintsPath() {
        return dataFolder() + "/complaints.json";
    }

public:
    static QJsonArray readArray(const QString &path) {
        QFile file(path);

        if (!file.exists())
            return QJsonArray();

        if (!file.open(QIODevice::ReadOnly))
            return QJsonArray();

        const QJsonDocument doc =
            QJsonDocument::fromJson(file.readAll());

        file.close();

        return doc.isArray() ? doc.array() : QJsonArray();
    }

    static bool writeArray(const QString &path,
                           const QJsonArray &array) {
        QFile file(path);

        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return false;

        file.write(
            QJsonDocument(array).toJson(QJsonDocument::Indented)
        );

        file.close();
        return true;
    }

    static QString hashPassword(const QString &password) {
        return QString(
            QCryptographicHash::hash(
                password.toUtf8(),
                QCryptographicHash::Sha256
            ).toHex()
        );
    }

    static bool registerCitizen(const QString &name,
                                const QString &username,
                                const QString &password) {
        QJsonArray users = readArray(usersPath());

        for (const QJsonValue &v : users) {
            if (v.toObject()["username"].toString()
                    .compare(username, Qt::CaseInsensitive) == 0) {
                return false;
            }
        }

        QJsonObject user;
        user["name"] = name;
        user["username"] = username;
        user["passwordHash"] = hashPassword(password);

        users.append(user);
        return writeArray(usersPath(), users);
    }

    static bool loginCitizen(const QString &username,
                             const QString &password,
                             QString &nameOut) {
        const QJsonArray users = readArray(usersPath());

        for (const QJsonValue &v : users) {
            const QJsonObject o = v.toObject();

            if (o["username"].toString()
                    .compare(username, Qt::CaseInsensitive) == 0 &&
                o["passwordHash"].toString() == hashPassword(password)) {
                nameOut = o["name"].toString();
                return true;
            }
        }

        return false;
    }

    static QList<Complaint> loadComplaints() {
        QList<Complaint> result;
        const QJsonArray array = readArray(complaintsPath());

        for (const QJsonValue &v : array)
            result.append(Complaint::fromJson(v.toObject()));

        return result;
    }

    static bool saveComplaints(const QList<Complaint> &complaints) {
        QJsonArray array;

        for (const Complaint &c : complaints)
            array.append(c.toJson());

        return writeArray(complaintsPath(), array);
    }

    static QString nextComplaintId() {
        const QList<Complaint> all = loadComplaints();
        int largest = 1000;

        for (const Complaint &c : all) {
            QString digits = c.getId();
            digits.remove("RH-");

            bool ok = false;
            const int n = digits.toInt(&ok);

            if (ok && n > largest)
                largest = n;
        }

        return QString("RH-%1").arg(largest + 1);
    }
};

// ==========================================
// MAIN APPLICATION WINDOW
// ==========================================

class ResolveHubWindow : public QMainWindow {
private:
    QWidget *central = nullptr;
    QStackedWidget *pages = nullptr;

    QLineEdit *loginUsername = nullptr;
    QLineEdit *loginPassword = nullptr;

    QLineEdit *regName = nullptr;
    QLineEdit *regUsername = nullptr;
    QLineEdit *regPassword = nullptr;

    QString currentUsername;
    QString currentName;
    bool isAdmin = false;

    QLineEdit *complaintLocation = nullptr;
    QComboBox *complaintCategory = nullptr;
    QComboBox *cityBox = nullptr;
    QComboBox *stateBox = nullptr;
    QTextEdit *complaintDescription = nullptr;

    QTableWidget *citizenTable = nullptr;
    QTableWidget *adminTable = nullptr;

    QComboBox *priorityBox = nullptr;
    QComboBox *departmentBox = nullptr;
    QComboBox *statusBox = nullptr;

    QLabel *selectedComplaintLabel = nullptr;
    QString selectedComplaintId;

    QStringList categories = {
        "Road Damage",
        "Corruption",
        "Water Supply Issues",
        "Police Complaint",
        "Electricity Problems",
        "Public Transport Issues",
        "Garbage Collection",
        "Street Light Issues",
        "Sewerage Problems",
        "Other"
    };

    QStringList departments = {
        "Public Works",
        "Water Department",
        "Electricity Department",
        "Police Department",
        "Sanitation Department",
        "Transport Department",
        "Municipal Corporation",
        "Anti-Corruption Cell",
        "Other"
    };

    // ======================================
    // CITY AND STATE DATABASE
    // ======================================

    QMap<QString, QString> cityStateMap = {
        {"Agra", "Uttar Pradesh"},
        {"Ahmedabad", "Gujarat"},
        {"Ajmer", "Rajasthan"},
        {"Aligarh", "Uttar Pradesh"},
        {"Amritsar", "Punjab"},
        {"Aurangabad", "Maharashtra"},
        {"Bengaluru", "Karnataka"},
        {"Bareilly", "Uttar Pradesh"},
        {"Bhopal", "Madhya Pradesh"},
        {"Bhubaneswar", "Odisha"},
        {"Bikaner", "Rajasthan"},
        {"Chandigarh", "Chandigarh"},
        {"Chennai", "Tamil Nadu"},
        {"Coimbatore", "Tamil Nadu"},
        {"Dehradun", "Uttarakhand"},
        {"Delhi", "Delhi"},
        {"Dhanbad", "Jharkhand"},
        {"Faridabad", "Haryana"},
        {"Ghaziabad", "Uttar Pradesh"},
        {"Gorakhpur", "Uttar Pradesh"},
        {"Gurugram", "Haryana"},
        {"Guwahati", "Assam"},
        {"Gwalior", "Madhya Pradesh"},
        {"Haridwar", "Uttarakhand"},
        {"Howrah", "West Bengal"},
        {"Hyderabad", "Telangana"},
        {"Indore", "Madhya Pradesh"},
        {"Jabalpur", "Madhya Pradesh"},
        {"Jaipur", "Rajasthan"},
        {"Jalandhar", "Punjab"},
        {"Jammu", "Jammu and Kashmir"},
        {"Jamshedpur", "Jharkhand"},
        {"Jhansi", "Uttar Pradesh"},
        {"Jodhpur", "Rajasthan"},
        {"Kanpur", "Uttar Pradesh"},
        {"Kochi", "Kerala"},
        {"Kolkata", "West Bengal"},
        {"Kota", "Rajasthan"},
        {"Kozhikode", "Kerala"},
        {"Lucknow", "Uttar Pradesh"},
        {"Ludhiana", "Punjab"},
        {"Madurai", "Tamil Nadu"},
        {"Meerut", "Uttar Pradesh"},
        {"Mumbai", "Maharashtra"},
        {"Mysuru", "Karnataka"},
        {"Nagpur", "Maharashtra"},
        {"Nashik", "Maharashtra"},
        {"Noida", "Uttar Pradesh"},
        {"Patna", "Bihar"},
        {"Prayagraj", "Uttar Pradesh"},
        {"Pune", "Maharashtra"},
        {"Raipur", "Chhattisgarh"},
        {"Rajkot", "Gujarat"},
        {"Ranchi", "Jharkhand"},
        {"Saharanpur", "Uttar Pradesh"},
        {"Shimla", "Himachal Pradesh"},
        {"Siliguri", "West Bengal"},
        {"Srinagar", "Jammu and Kashmir"},
        {"Surat", "Gujarat"},
        {"Thane", "Maharashtra"},
        {"Thiruvananthapuram", "Kerala"},
        {"Udaipur", "Rajasthan"},
        {"Vadodara", "Gujarat"},
        {"Varanasi", "Uttar Pradesh"},
        {"Vijayawada", "Andhra Pradesh"},
        {"Visakhapatnam", "Andhra Pradesh"}
    };

    QStringList states = {
        "Andhra Pradesh",
        "Arunachal Pradesh",
        "Assam",
        "Bihar",
        "Chhattisgarh",
        "Goa",
        "Gujarat",
        "Haryana",
        "Himachal Pradesh",
        "Jharkhand",
        "Karnataka",
        "Kerala",
        "Madhya Pradesh",
        "Maharashtra",
        "Manipur",
        "Meghalaya",
        "Mizoram",
        "Nagaland",
        "Odisha",
        "Punjab",
        "Rajasthan",
        "Sikkim",
        "Tamil Nadu",
        "Telangana",
        "Tripura",
        "Uttar Pradesh",
        "Uttarakhand",
        "West Bengal",
        "Delhi",
        "Jammu and Kashmir",
        "Ladakh",
        "Chandigarh",
        "Puducherry"
    };

    // ======================================
    // CITY AUTOCOMPLETE SETUP
    // ======================================

    void setupCityAutocomplete() {
        cityBox->setEditable(true);
        cityBox->setInsertPolicy(QComboBox::NoInsert);
        cityBox->addItem("");

        QStringList cities = cityStateMap.keys();
        cities.sort();

        cityBox->addItems(cities);

        QCompleter *completer = new QCompleter(cities, cityBox);
        completer->setCaseSensitivity(Qt::CaseInsensitive);
        completer->setFilterMode(Qt::MatchStartsWith);
        completer->setCompletionMode(QCompleter::PopupCompletion);

        cityBox->setCompleter(completer);

        stateBox->addItem("Select State");
        stateBox->addItems(states);

        connect(cityBox, &QComboBox::currentTextChanged,
                this, [this](const QString &city) {
            const QString selectedCity = city.trimmed();

            if (cityStateMap.contains(selectedCity)) {
                stateBox->setCurrentText(cityStateMap.value(selectedCity));
            }
        });
    }

    // ======================================
    // APPLICATION STYLING
    // ======================================

    void styleApp() {
        setStyleSheet(R"(
            QMainWindow, QWidget {
                background-color: #E7EDF5;
                color: #263449;
                font-family: "Segoe UI";
                font-size: 10pt;
            }

            QLabel {
                background: transparent;
                color: #263449;
            }

            QLabel#brand {
                font-size: 29pt;
                font-weight: 800;
                color: #172B4D;
                padding: 7px;
            }

            QLabel#subtitle {
                color: #62758C;
                font-size: 10pt;
            }

            QGroupBox {
                background-color: #DCE5F0;
                border: 1px solid #C5D2E1;
                border-radius: 14px;
                margin-top: 19px;
                padding: 17px;
                font-weight: 700;
                color: #243B5A;
            }

            QGroupBox::title {
                subcontrol-origin: margin;
                left: 15px;
                padding: 3px 9px;
                color: #147B76;
                background-color: #E7EDF5;
            }

            QLineEdit, QTextEdit, QComboBox {
                background-color: #CFDAE8;
                color: #263449;
                border: 1px solid #B6C6D9;
                border-radius: 9px;
                padding: 11px;
                selection-background-color: #168C83;
                selection-color: white;
            }

            QLineEdit:hover, QTextEdit:hover, QComboBox:hover {
                border: 1px solid #168C83;
            }

            QLineEdit:focus, QTextEdit:focus, QComboBox:focus {
                border: 2px solid #168C83;
                background-color: #DDE8F1;
                padding: 10px;
            }

            QComboBox::drop-down {
                border: none;
                width: 27px;
            }

            QComboBox QAbstractItemView {
                background-color: #E2EAF3;
                color: #263449;
                border: 1px solid #BCCBDD;
                selection-background-color: #BFE2DC;
                selection-color: #145D57;
                padding: 5px;
            }

            QPushButton {
                background-color: #168C83;
                color: white;
                border: none;
                border-radius: 9px;
                padding: 12px 19px;
                font-weight: 700;
            }

            QPushButton:hover {
                background-color: #11766F;
            }

            QPushButton:pressed {
                background-color: #0D5F59;
            }

            QPushButton#secondary {
                background-color: #C7D5E6;
                color: #263D5B;
                border: 1px solid #B4C4D8;
            }

            QPushButton#secondary:hover {
                background-color: #B6C9DD;
            }

            QTableWidget {
                background-color: #DCE5F0;
                alternate-background-color: #D0DCE9;
                color: #263449;
                border: 1px solid #C1CFDE;
                border-radius: 11px;
                gridline-color: #C8D5E3;
                selection-background-color: #BCE2DB;
                selection-color: #145D57;
                outline: none;
            }

            QTableWidget::item {
                padding: 9px;
                border: none;
            }

            QHeaderView::section {
                background-color: #243D5B;
                color: white;
                font-weight: 700;
                border: none;
                padding: 13px 8px;
            }

            QStatusBar {
                background-color: #D0DCE9;
                color: #344B68;
                border-top: 1px solid #BCCBDB;
            }

            QMessageBox {
                background-color: #DCE5F0;
                color: #263449;
            }

            QLabel#totalStats {
                background-color: #C9DCF2;
                color: #244A78;
                border-left: 5px solid #3975BA;
                border-radius: 11px;
                padding: 17px;
                font-size: 11pt;
                font-weight: 800;
            }

            QLabel#pendingStats {
                background-color: #F3E4C5;
                color: #895B12;
                border-left: 5px solid #D69B31;
                border-radius: 11px;
                padding: 17px;
                font-size: 11pt;
                font-weight: 800;
            }

            QLabel#resolvedStats {
                background-color: #CDE8DB;
                color: #216B4B;d
                border-left: 5px solid #31976A;
                border-radius: 11px;
                padding: 17px;
                font-size: 11pt;
                font-weight: 800;
            }
        )");
    }

    // ======================================
    // REUSABLE GUI FUNCTIONS
    // ======================================

    QLabel *heading(const QString &text,
                    const QString &objectName = QString()) {
        auto *label = new QLabel(text);
        label->setWordWrap(true);

        if (!objectName.isEmpty())
            label->setObjectName(objectName);

        return label;
    }
QPushButton *button(const QString &text,
                        const QString &name = QString()) {
        auto *b = new QPushButton(text);

        if (!name.isEmpty())
            b->setObjectName(name);

        b->setCursor(Qt::PointingHandCursor);
        return b;
    }

    void showMessage(const QString &title,
                     const QString &message) {
        QMessageBox::information(this, title, message);
    }

    void showError(const QString &message) {
        QMessageBox::warning(this, "Resolve Hub", message);
    }

    // ======================================
    // LOGIN PAGE
    // ======================================

    void buildLoginPage() {
        auto *page = new QWidget;
        auto *outer = new QVBoxLayout(page);

        outer->setContentsMargins(65, 35, 65, 35);
        outer->addStretch();

        auto *brand = heading("RESOLVE HUB", "brand");
        brand->setAlignment(Qt::AlignCenter);
        outer->addWidget(brand);

        auto *subtitle = heading(
            "CITIZEN GRIEVANCE & PUBLIC SERVICE PORTAL",
            "subtitle"
        );
        subtitle->setAlignment(Qt::AlignCenter);
        outer->addWidget(subtitle);
        auto *tagline = heading("Your Voice. Our Responsibility.");
        tagline->setAlignment(Qt::AlignCenter);
        tagline->setStyleSheet(
            "color: #168C83; font-size: 13pt; font-weight: 700; padding: 8px;"
        );
        outer->addWidget(tagline);
        outer->addSpacing(20);

        auto *card = new QGroupBox("SIGN IN TO YOUR ACCOUNT");
        card->setMaximumWidth(490);

        auto *form = new QFormLayout(card);
        form->setSpacing(15);
        form->setContentsMargins(25, 28, 25, 25);

        loginUsername = new QLineEdit;
        loginUsername->setPlaceholderText("Enter your username");

        loginPassword = new QLineEdit;
        loginPassword->setPlaceholderText("Enter your password");
        loginPassword->setEchoMode(QLineEdit::Password);
        form->addRow("Username", loginUsername);
        form->addRow("Password", loginPassword);

        auto *loginBtn = button("Sign In");
        auto *registerBtn = button("Create Citizen Account", "secondary");

        auto *adminHint = heading(
            "DEMO ADMIN ACCESS\nUsername: admin   |   Password: admin123"
        );
        adminHint->setAlignment(Qt::AlignCenter);
        adminHint->setStyleSheet("color: #536B83; font-size: 9pt; padding: 8px;");

        form->addRow(loginBtn);
        form->addRow(registerBtn);
        form->addRow(adminHint);

        auto *center = new QHBoxLayout;
        center->addStretch();
        center->addWidget(card);
        center->addStretch();

        outer->addLayout(center);
        outer->addStretch();

        auto *footer = heading(
            "A smarter and transparent approach to public grievance management"
        );
        footer->setAlignment(Qt::AlignCenter);
        footer->setStyleSheet("color: #71839A; font-size: 9pt;");
        outer->addWidget(footer);

        connect(loginBtn, &QPushButton::clicked,
                this, [this]() { login(); });

        connect(registerBtn, &QPushButton::clicked,
                this, [this]() { pages->setCurrentIndex(1); });

        pages->addWidget(page);
    }

    // ======================================
    // REGISTRATION PAGE
    // ======================================

       void buildRegisterPage() {
        auto *page = new QWidget;
        auto *outer = new QVBoxLayout(page);

        outer->setContentsMargins(70, 45, 70, 45);
        outer->addStretch();

        auto *title = heading("CREATE YOUR ACCOUNT", "brand");
        title->setAlignment(Qt::AlignCenter);
        outer->addWidget(title);

        auto *subtitle = heading(
            "Join Resolve Hub and make your voice heard"
        );
        subtitle->setAlignment(Qt::AlignCenter);
        subtitle->setStyleSheet("color: #61748C;");
        outer->addWidget(subtitle);
        outer->addSpacing(20);

        auto *card = new QGroupBox("CITIZEN REGISTRATION");
        card->setMaximumWidth(560);

        auto *form = new QFormLayout(card);
        form->setSpacing(15);
        form->setContentsMargins(25, 28, 25, 25);

        regName = new QLineEdit;
        regName->setPlaceholderText("Enter your full name");

        regUsername = new QLineEdit;
        regUsername->setPlaceholderText("Choose a username");

        regPassword = new QLineEdit;
        regPassword->setPlaceholderText("Minimum 6 characters");
        regPassword->setEchoMode(QLineEdit::Password);

        form->addRow("Full Name", regName);
        form->addRow("Username", regUsername);
        form->addRow("Password", regPassword);

        auto *createBtn = button("Create Account");
        auto *backBtn = button("Back to Login", "secondary");
        form->addRow(createBtn);
        form->addRow(backBtn);

        auto *center = new QHBoxLayout;
        center->addStretch();
        center->addWidget(card);
        center->addStretch();

        outer->addLayout(center);
        outer->addStretch();

        connect(createBtn, &QPushButton::clicked,
                this, [this]() { registerCitizen(); });

        connect(backBtn, &QPushButton::clicked,
                this, [this]() { pages->setCurrentIndex(0); });

        pages->addWidget(page);
    }

    // ======================================
    // CITIZEN DASHBOARD
    // ======================================

    void buildCitizenPage() {
        auto *page = new QWidget;
        auto *layout = new QVBoxLayout(page);

        layout->setContentsMargins(25, 20, 25, 20);
        layout->setSpacing(15);

        auto *top = new QHBoxLayout;

        auto *welcome = heading("CITIZEN PORTAL", "brand");
        top->addWidget(welcome);
        top->addStretch();

        auto *who = heading("Signed in as citizen");
        who->setObjectName("subtitle");
        top->addWidget(who);

        auto *logoutBtn = button("Log Out", "secondary");
        top->addWidget(logoutBtn);

        layout->addLayout(top);

        auto *content = new QHBoxLayout;
        content->setSpacing(18);

        // COMPLAINT FORM

        auto *formBox = new QGroupBox("SUBMIT A PUBLIC COMPLAINT");
        auto *form = new QFormLayout(formBox);

        form->setSpacing(13);
        form->setContentsMargins(20, 24, 20, 20);

        complaintCategory = new QComboBox;
        complaintCategory->addItems(categories);

        complaintLocation = new QLineEdit;
        complaintLocation->setPlaceholderText("Enter street, area or landmark");

        cityBox = new QComboBox;
        stateBox = new QComboBox;

        setupCityAutocomplete();

        cityBox->setMinimumWidth(180);
        stateBox->setMinimumWidth(180);

        complaintDescription = new QTextEdit;
        complaintDescription->setPlaceholderText(
            "Describe the issue and provide useful details..."
        );
        complaintDescription->setMinimumHeight(100);

        auto *submitBtn = button("Submit Complaint");

        form->addRow("Category", complaintCategory);
        form->addRow("Street / Area", complaintLocation);
        form->addRow("City (type to search)", cityBox);
        form->addRow("State", stateBox);
        form->addRow("Description", complaintDescription);
        form->addRow(submitBtn);

        content->addWidget(formBox, 3);

        // INFORMATION CARD

        auto *infoBox = new QGroupBox("HOW RESOLVE HUB WORKS");
        auto *infoLayout = new QVBoxLayout(infoBox);
        infoLayout->setSpacing(16);

        auto *step1 = heading(
            "01  Submit your complaint\n\n"
            "Choose the category, city and state, and provide the location."
        );

        auto *step2 = heading(
            "02  Administrative review\n\n"
            "The administrator reviews your complaint and assigns a department."
        );

        auto *step3 = heading(
            "03  Track progress\n\n"
            "Monitor the priority, status and latest updates."
        );

        step1->setStyleSheet("color: #315B82; font-weight: 600;");
        step2->setStyleSheet("color: #147B76; font-weight: 600;");
        step3->setStyleSheet("color: #477A59; font-weight: 600;");

        infoLayout->addWidget(step1);
        infoLayout->addWidget(step2);
        infoLayout->addWidget(step3);
        infoLayout->addStretch();

        content->addWidget(infoBox, 2);
        layout->addLayout(content);

        // COMPLAINT HISTORY

        auto *historyBox = new QGroupBox("MY COMPLAINT HISTORY");
        auto *historyLayout = new QVBoxLayout(historyBox);

        citizenTable = new QTableWidget(0, 9);

        citizenTable->setHorizontalHeaderLabels({
            "Complaint ID",
            "Category",
            "Street / Area",
            "City",
            "State",
            "Priority",
            "Department",
            "Status",
            "Last Updated"
        });

        citizenTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        citizenTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        citizenTable->setAlternatingRowColors(true);

        citizenTable->horizontalHeader()->setSectionResizeMode(
            QHeaderView::ResizeToContents
        );
        citizenTable->horizontalHeader()->setStretchLastSection(true);
        citizenTable->verticalHeader()->setVisible(false);
        citizenTable->setMinimumHeight(190);

        historyLayout->addWidget(citizenTable);
        layout->addWidget(historyBox, 2);

        connect(submitBtn, &QPushButton::clicked,
                this, [this]() { submitComplaint(); });

        connect(logoutBtn, &QPushButton::clicked,
                this, [this]() { logout(); });

        pages->addWidget(page);
    }

    // ======================================
    // ADMIN DASHBOARD
    // ======================================
void buildAdminPage() {
        auto *page = new QWidget;
        auto *layout = new QVBoxLayout(page);

        layout->setContentsMargins(25, 20, 25, 20);
        layout->setSpacing(15);

        auto *top = new QHBoxLayout;

        auto *title = heading("ADMIN DASHBOARD", "brand");
        top->addWidget(title);
        top->addStretch();

        auto *adminSubtitle = heading("Resolve Hub  |  Administration");
        adminSubtitle->setObjectName("subtitle");
        top->addWidget(adminSubtitle);

        auto *logoutBtn = button("Log Out", "secondary");
        top->addWidget(logoutBtn);

        layout->addLayout(top);

        // STATISTICS

        auto *stats = new QHBoxLayout;
        stats->setSpacing(18);
        stats->setContentsMargins(5, 10, 5, 10);

        auto *totalLabel = heading("TOTAL COMPLAINTS: 0");
        auto *pendingLabel = heading("PENDING: 0");
        auto *resolvedLabel = heading("RESOLVED: 0");

        totalLabel->setObjectName("totalStats");
        pendingLabel->setObjectName("pendingStats");
        resolvedLabel->setObjectName("resolvedStats");

        for (QLabel *label : {totalLabel, pendingLabel, resolvedLabel}) {
            label->setMinimumHeight(75);
            label->setAlignment(Qt::AlignCenter);
            label->setSizePolicy(
                QSizePolicy::Expanding,
                QSizePolicy::Preferred
            );
            stats->addWidget(label);
        }

        layout->addLayout(stats);

        auto *tableTitle = heading("REGISTERED PUBLIC COMPLAINTS");
        tableTitle->setStyleSheet(
            "font-size: 12pt; font-weight: 800; color: #243D5B; padding: 5px;"
        );
        layout->addWidget(tableTitle);

        // ADMIN TABLE NOW HAS 10 COLUMNS

        adminTable = new QTableWidget(0, 10);

        adminTable->setHorizontalHeaderLabels({
            "ID",
            "Citizen",
            "Category",
            "Street / Area",
            "City",
            "State",
            "Priority",
            "Department",
            "Status",
            "Updated"
        });

       adminTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        adminTable->setSelectionMode(QAbstractItemView::SingleSelection);
        adminTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        adminTable->setAlternatingRowColors(true);

        adminTable->horizontalHeader()->setSectionResizeMode(
            QHeaderView::ResizeToContents
        );
        adminTable->horizontalHeader()->setStretchLastSection(true);
        adminTable->verticalHeader()->setVisible(false);

        layout->addWidget(adminTable, 3);

        // COMPLAINT MANAGEMENT

        auto *editBox = new QGroupBox("MANAGE SELECTED COMPLAINT");
        auto *editLayout = new QGridLayout(editBox);

        editLayout->setSpacing(12);
        editLayout->setContentsMargins(20, 25, 20, 20);

        selectedComplaintLabel = heading(
            "Select a complaint from the table above."
        );
        selectedComplaintLabel->setStyleSheet(
            "color: #147B76; font-weight: 700; padding: 5px;"
        );

        priorityBox = new QComboBox;
        priorityBox->addItems({"Low", "Medium", "High", "Critical"});

        departmentBox = new QComboBox;
        departmentBox->addItems(departments);

        statusBox = new QComboBox;
        statusBox->addItems({"Pending", "In Progress", "Resolved", "Closed"});

        auto *saveBtn = button("Save Changes");
        auto *refreshBtn = button("Refresh", "secondary");

        editLayout->addWidget(selectedComplaintLabel, 0, 0, 1, 4);
        editLayout->addWidget(new QLabel("Priority"), 1, 0);
        editLayout->addWidget(priorityBox, 1, 1);
        editLayout->addWidget(new QLabel("Department"), 1, 2);
        editLayout->addWidget(departmentBox, 1, 3);
        editLayout->addWidget(new QLabel("Status"), 2, 0);
        editLayout->addWidget(statusBox, 2, 1);
        editLayout->addWidget(saveBtn, 2, 2);
        editLayout->addWidget(refreshBtn, 2, 3);

        layout->addWidget(editBox, 1);

        connect(adminTable, &QTableWidget::itemSelectionChanged,
                this, [this]() { loadSelectedComplaint(); });

        connect(saveBtn, &QPushButton::clicked,
                this, [this]() { saveAdminChanges(); });

        connect(refreshBtn, &QPushButton::clicked,
                this, [this]() { refreshAdminTable(); });

        connect(logoutBtn, &QPushButton::clicked,
                this, [this]() { logout(); });

        pages->addWidget(page);
    }

    // ======================================
    // LOGIN FUNCTION
    // ======================================

    void login() {
        const QString username = loginUsername->text().trimmed();
        const QString password = loginPassword->text();
        if (username.isEmpty() || password.isEmpty()) {
            showError("Enter both username and password.");
            return;
        }

        if (username.compare("admin", Qt::CaseInsensitive) == 0 &&
            password == "admin123") {

            currentUsername = "admin";
            currentName = "Resolve Hub Administrator";
            isAdmin = true;

            refreshAdminTable();
            pages->setCurrentIndex(3);

            statusBar()->showMessage("Signed in as Administrator");
            return;
        }

        QString fullName;

        if (DataStore::loginCitizen(username, password, fullName)) {
            currentUsername = username;
            currentName = fullName;
            isAdmin = false;

            refreshCitizenTable();
            pages->setCurrentIndex(2);

            statusBar()->showMessage("Welcome, " + fullName);
        } else {
            showError(
                "Login failed. Check your details or create a citizen account first."
            );
        }
    }

    // ======================================
    // CITIZEN REGISTRATION
    // ======================================

    void registerCitizen() {
        const QString name = regName->text().trimmed();
        const QString username = regUsername->text().trimmed();
        const QString password = regPassword->text();

        if (name.isEmpty() || username.isEmpty() || password.isEmpty()) {
            showError("Please complete all registration fields.");
            return;
        }

        if (username.compare("admin", Qt::CaseInsensitive) == 0) {
            showError("Please choose a different username.");
            return;
        }

        if (password.length() < 6) {
            showError("Use a password with at least 6 characters.");
            return;
        }

        if (!DataStore::registerCitizen(name, username, password)) {
            showError(
                "That username already exists, or the user file could not be saved."
            );
            return;
        }

        regName->clear();
        regUsername->clear();
        regPassword->clear();

        showMessage(
            "Account Created",
            "Your account was created successfully. You can now log in."
        );

        pages->setCurrentIndex(0);
    }

    // ======================================
    // SUBMIT COMPLAINT
    // ======================================

    void submitComplaint() {
        const QString location = complaintLocation->text().trimmed();
        const QString city = cityBox->currentText().trimmed();
        const QString state = stateBox->currentText().trimmed();
        const QString description =
            complaintDescription->toPlainText().trimmed();
        if (location.isEmpty() || city.isEmpty() ||
            state.isEmpty() || state == "Select State" ||
            description.isEmpty()) {

            showError(
                "Please enter the street/area, city, state and description."
            );
            return;
        }

        // Check that the entered city belongs to our city list.
        if (!cityStateMap.contains(city)) {
            showError(
                "Please select a city from the suggestions list."
            );
            return;
        }

        // Verify the selected state matches the city.
        if (cityStateMap.value(city) != state) {
            showError(
                "The selected state does not match the selected city."
            );
            return;
        }

        if (description.length() < 10) {
            showError(
                "Please add a little more detail (at least 10 characters)."
            );
            return;
        }

        QList<Complaint> all = DataStore::loadComplaints();

        Complaint complaint(
            DataStore::nextComplaintId(),
            currentUsername,
            complaintCategory->currentText(),
            location,
            city,
            state,
            description
        );

        const QString id = complaint.getId();
        all.append(complaint);

        if (!DataStore::saveComplaints(all)) {
            showError(
                "Could not save complaint. Check that the application folder is writable."
            );
            return;
        }

        complaintLocation->clear();
        cityBox->setCurrentIndex(0);
        cityBox->setEditText("");
        stateBox->setCurrentIndex(0);
        complaintDescription->clear();

        refreshCitizenTable();

        showMessage(
            "Complaint Submitted",
            "Your complaint has been registered.\n\nComplaint ID: "
            + id +
            "\nKeep this ID for your records."
        );
    }

    // ======================================
    // REFRESH CITIZEN TABLE
    // ======================================

    void refreshCitizenTable() {
        if (!citizenTable)
            return;

        const QList<Complaint> all = DataStore::loadComplaints();
        citizenTable->setRowCount(0);

        for (const Complaint &c : all) {
            if (c.getCitizenUsername().compare(
                    currentUsername, Qt::CaseInsensitive) != 0) {
                continue;
            }

            const int row = citizenTable->rowCount();
            citizenTable->insertRow(row);

            const QStringList values = {
                c.getId(),
                c.getCategory(),
                c.getLocation(),
                c.getCity(),
                c.getState(),
                c.getPriority(),
                c.getDepartment(),
                c.getStatus(),
                c.getUpdatedAt()
            };

            for (int col = 0; col < values.size(); ++col) {
                auto *item = new QTableWidgetItem(values[col]);
                citizenTable->setItem(row, col, item);
            }
        }
    }

    // ======================================
    // REFRESH ADMIN DASHBOARD
    // ======================================

    void refreshAdminTable() {
        if (!adminTable)
            return;

        const QList<Complaint> all = DataStore::loadComplaints();
        adminTable->setRowCount(0);

        int pending = 0;
        int resolved = 0;

        for (const Complaint &c : all) {
            if (c.getStatus() == "Pending")
                ++pending;

            if (c.getStatus() == "Resolved" ||
                c.getStatus() == "Closed") {
                ++resolved;
            }

            const int row = adminTable->rowCount();
            adminTable->insertRow(row);

            const QStringList values = {
                c.getId(),
                c.getCitizenUsername(),
                c.getCategory(),
                c.getLocation(),
                c.getCity(),
                c.getState(),
                c.getPriority(),
                c.getDepartment(),
                c.getStatus(),
                c.getUpdatedAt()
            };

            for (int col = 0; col < values.size(); ++col) {
                auto *item = new QTableWidgetItem(values[col]);
                adminTable->setItem(row, col, item);
            }
        }
      if (auto *l = findChild<QLabel *>("totalStats")) {
            l->setText("TOTAL COMPLAINTS: " + QString::number(all.size()));
        }

        if (auto *l = findChild<QLabel *>("pendingStats")) {
            l->setText("PENDING: " + QString::number(pending));
        }

        if (auto *l = findChild<QLabel *>("resolvedStats")) {
            l->setText("RESOLVED / CLOSED: " + QString::number(resolved));
        }

        selectedComplaintId.clear();

        if (selectedComplaintLabel) {
            selectedComplaintLabel->setText(
                "Select a complaint from the table above."
            );
        }
    }

    // ======================================
    // LOAD SELECTED COMPLAINT
    // ======================================

    void loadSelectedComplaint() {
        if (!adminTable || !priorityBox ||
            !departmentBox || !statusBox) {
            return;
        }

        const int row = adminTable->currentRow();

        if (row < 0 || !adminTable->item(row, 0))
            return;

        selectedComplaintId = adminTable->item(row, 0)->text();

        const QList<Complaint> all = DataStore::loadComplaints();

        for (const Complaint &c : all) {
            if (c.getId() == selectedComplaintId) {
                selectedComplaintLabel->setText(
                    "Selected: " + c.getId() +
                    " | " + c.getCategory() +
                    " | " + c.getCity() +
                    ", " + c.getState() +
                    " | " + c.getDescription()
                );

                priorityBox->setCurrentText(c.getPriority());
                departmentBox->setCurrentText(c.getDepartment());
                statusBox->setCurrentText(c.getStatus());
                return;
            }
        }
    }

    // ======================================
    // SAVE ADMIN CHANGES
    // ======================================

    void saveAdminChanges() {
        if (selectedComplaintId.isEmpty()) {
            showError("Select a complaint in the table first.");
            return;
        }

        QList<Complaint> all = DataStore::loadComplaints();
        bool found = false;

        for (Complaint &c : all) {
            if (c.getId() == selectedComplaintId) {
                c.setPriority(priorityBox->currentText());
                c.setDepartment(departmentBox->currentText());
                c.setStatus(statusBox->currentText());

                found = true;
                break;
            }
        }

        if (!found || !DataStore::saveComplaints(all)) {
            showError("Could not save the complaint changes.");
            return;
        }

        const QString updatedId = selectedComplaintId;

        refreshAdminTable();

        showMessage(
            "Complaint Updated",
            "Complaint " + updatedId +
            " has been updated successfully."
        );
    }

    // ======================================
    // LOGOUT
    // ======================================

    void logout() {
        currentUsername.clear();
        currentName.clear();
        isAdmin = false;

        loginPassword->clear();
        pages->setCurrentIndex(0);

        statusBar()->showMessage("Logged out successfully");
    }

public:
    // ======================================
    // CONSTRUCTOR
    // ======================================

    ResolveHubWindow() {
        setWindowTitle("Resolve Hub | Citizen Complaint Portal");
        resize(1350, 850);
        setMinimumSize(1000, 700);

        styleApp();

        central = new QWidget;
        auto *root = new QVBoxLayout(central);
        root->setContentsMargins(0, 0, 0, 0);

        pages = new QStackedWidget;
        root->addWidget(pages);

        setCentralWidget(central);

        buildLoginPage();
        buildRegisterPage();
        buildCitizenPage();
        buildAdminPage();

        statusBar()->showMessage("Welcome to Resolve Hub");
    }
};

// ==========================================
// MAIN FUNCTION
// ==========================================

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QApplication::setApplicationName("Resolve Hub");
    QApplication::setOrganizationName("ResolveHubPBL");

    ResolveHubWindow window;
    window.show();

    return app.exec();
}
    




