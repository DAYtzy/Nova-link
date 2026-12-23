#include "models.h"
#include <Wt/WApplication.h>
#include <Wt/WServer.h>
#include <Wt/WContainerWidget.h>
#include <Wt/WText.h>
#include <Wt/WLineEdit.h>
#include <Wt/WPushButton.h>
#include <Wt/WAnchor.h>
#include <Wt/WImage.h>
#include <Wt/WComboBox.h>
#include <Wt/WLink.h>
#include <Wt/WEnvironment.h>
#include <Wt/WCssStyleSheet.h>
#include <Wt/Auth/AuthService.h>
#include <Wt/Auth/HashFunction.h>
#include <Wt/Auth/Identity.h>
#include <Wt/Auth/PasswordService.h>
#include <Wt/Auth/PasswordVerifier.h>
#include <Wt/Dbo/FixedSqlConnectionPool.h>
#include <Wt/Dbo/backend/Postgres.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <regex>
#include <vector>

static Wt::Auth::AuthService authService;
static Wt::Auth::PasswordService passwords(authService);

static const std::vector<std::pair<std::string, std::string>> COLORS = {
  {"Ungu", "#7c5cff"}, {"Biru", "#2563eb"}, {"Hijau", "#15803d"},
  {"Merah", "#dc2626"}, {"Merah muda", "#db2777"}};
static const std::vector<std::pair<std::string, std::string>> BACKGROUNDS = {
  {"Hitam", "#000000"}, {"Biru malam", "#0b1026"},
  {"Ungu gelap", "#1a0b2e"}, {"Hijau gelap", "#071a12"}};

static bool validUrl(const std::string& u) {
  static const std::regex re(R"(^https?://[^\s"'<>\\]+$)", std::regex::icase);
  return u.size() <= 500 && std::regex_match(u, re);
}

class NovaApp : public Wt::WApplication {
public:
  NovaApp(const Wt::WEnvironment& env, dbo::SqlConnectionPool& pool)
    : Wt::WApplication(env), session_(pool) {
    setTitle("Nova Link");
    addMetaHeader("viewport", "width=device-width, initial-scale=1");
    css("body", "background:#000;color:#fff;font-family:system-ui,sans-serif;margin:0");
    css(".page", "max-width:440px;margin:auto;padding:24px 16px;text-align:center");
    css("input,select", "box-sizing:border-box;width:100%;margin:5px 0;padding:12px;"
        "background:#151515;color:#fff;border:1px solid #444;border-radius:10px");
    css("button,.btn", "display:inline-block;margin:4px;padding:12px 16px;border:0;"
        "border-radius:10px;background:#7c5cff;color:#fff;cursor:pointer;text-decoration:none");
    css(".wide", "display:block;margin:10px 0;overflow-wrap:anywhere");
    css(".avatar", "width:96px;height:96px;border-radius:50%;object-fit:cover");
    css(".card", "border:1px solid #333;border-radius:14px;padding:10px;margin:12px 0");
    css("p,h1,h2", "overflow-wrap:anywhere");
    internalPathChanged().connect(this, &NovaApp::render);
    render();
  }

private:
  Session session_;

  void css(const std::string& selector, const std::string& rule) {
    styleSheet().addRule(selector, rule);
  }
  // Semua teks dibuat Plain: tag HTML dari pengguna tidak dijalankan
  static Wt::WText* text(Wt::WContainerWidget* p, const std::string& s) {
    auto t = p->addNew<Wt::WText>(Wt::WString::fromUTF8(s), Wt::TextFormat::Plain);
    t->setInline(false);
    return t;
  }
  static Wt::WLineEdit* input(Wt::WContainerWidget* p, const std::string& hint,
                              const std::string& value = "", int max = 500) {
    auto e = p->addNew<Wt::WLineEdit>(Wt::WString::fromUTF8(value));
    e->setPlaceholderText(hint);
    e->setMaxLength(max);
    return e;
  }
  static Wt::WPushButton* button(Wt::WContainerWidget* p, const std::string& label) {
    return p->addNew<Wt::WPushButton>(Wt::WString::fromUTF8(label));
  }
  void go(const std::string& path) { setInternalPath(path, false); }
  void refreshPage() { render(); }

  void render() {
    root()->clear();
    root()->setAttributeValue("style", "");
    auto page = root()->addNew<Wt::WContainerWidget>();
    page->addStyleClass("page");
    const std::string path = internalPath();
    if (path.rfind("/u/", 0) == 0) publicPage(page, path.substr(3));
    else if (session_.login.loggedIn()) dashboard(page);
    else authPage(page);
  }

  void authPage(Wt::WContainerWidget* p) {
    text(p, "Nova Link")->setAttributeValue("style", "font-size:32px;font-weight:700");
    text(p, "Semua tautanmu di satu halaman. Bagian dari NOVA WAWA.");
    auto user = input(p, "Username (a-z, 0-9, _)", "", 24);
    auto pass = input(p, "Kata sandi (8-72 karakter)", "", 72);
    pass->setEchoMode(Wt::EchoMode::Password);
    auto masuk = button(p, "Masuk");
    auto daftar = button(p, "Daftar");
    auto msg = text(p, "");

    masuk->clicked().connect([=] {
      bool ok = false;
      {
        dbo::Transaction t(session_);
        auto u = session_.users->findWithIdentity(Wt::Auth::Identity::LoginName, user->text());
        if (u.isValid() && passwords.verifyPassword(u, pass->text())
              == Wt::Auth::PasswordResult::PasswordValid) {
          changeSessionId();
          session_.login.login(u);
          ok = true;
        }
      }
      if (ok) { go("/dashboard"); refreshPage(); }
      else msg->setText("Gagal masuk. Periksa data, atau tunggu sebentar lalu coba lagi.");
    });

    daftar->clicked().connect([=] {
      const std::string name = user->text().toUTF8();
      const std::string secret = pass->text().toUTF8();
      if (!std::regex_match(name, std::regex("^[a-z0-9_]{3,24}$")))
        { msg->setText("Username 3-24 karakter: a-z, 0-9, _"); return; }
      if (secret.size() < 8 || secret.size() > 72)   // batas bcrypt 72 byte
        { msg->setText("Kata sandi harus 8-72 karakter."); return; }
      try {
        dbo::Transaction t(session_);
        if (session_.users->findWithIdentity(Wt::Auth::Identity::LoginName, user->text()).isValid())
          { msg->setText("Username sudah dipakai."); return; }
        auto u = session_.users->registerNew();
        u.addIdentity(Wt::Auth::Identity::LoginName, user->text());
        passwords.updatePassword(u, pass->text());
        auto profile = std::make_unique<Profile>();
        profile->name = name;
        auto saved = session_.add(std::move(profile));
        session_.users->find(u).modify()->setUser(saved);
        changeSessionId();
        session_.login.login(u);
        t.commit();
      } catch (const dbo::Exception&) {
        session_.login.logout();
        msg->setText("Pendaftaran gagal. Coba username lain.");
        return;
      }
      go("/dashboard");
      refreshPage();
    });
  }

  void dashboard(Wt::WContainerWidget* p) {
    dbo::Transaction t(session_);
    auto me = session_.me();
    const std::string username =
      session_.login.user().identity(Wt::Auth::Identity::LoginName).toUTF8();

    text(p, "Dashboard")->setAttributeValue("style", "font-size:26px;font-weight:700");
    auto view = p->addNew<Wt::WAnchor>(
      Wt::WLink(Wt::LinkType::InternalPath, "/u/" + username));
    view->setText("Lihat halaman publik");
    view->addStyleClass("btn");
    button(p, "Keluar")->clicked().connect([=] {
      session_.login.logout();
      go("/");
      refreshPage();
    });

    // Profil dan tema
    auto box = p->addNew<Wt::WContainerWidget>();
    box->addStyleClass("card");
    auto name = input(box, "Nama", me->name, 60);
    auto bio = input(box, "Deskripsi", me->bio, 160);
    auto photo = input(box, "URL foto (https://...)", me->photo);
    auto color = box->addNew<Wt::WComboBox>();
    auto back = box->addNew<Wt::WComboBox>();
    auto shape = box->addNew<Wt::WComboBox>();
    for (std::size_t i = 0; i < COLORS.size(); ++i) {
      color->addItem("Tombol: " + COLORS[i].first);
      if (COLORS[i].second == me->color) color->setCurrentIndex(i);
    }
    for (std::size_t i = 0; i < BACKGROUNDS.size(); ++i) {
      back->addItem("Latar: " + BACKGROUNDS[i].first);
      if (BACKGROUNDS[i].second == me->background) back->setCurrentIndex(i);
    }
    for (auto s : {"Bentuk: kotak", "Bentuk: membulat", "Bentuk: pil"}) shape->addItem(s);
    shape->setCurrentIndex(me->shape);
    auto save = button(box, "Simpan profil");
    auto info = text(box, "");
    save->clicked().connect([=] {
      const std::string img = photo->text().toUTF8();
      if (!img.empty() && !validUrl(img))
        { info->setText("URL foto harus http atau https."); return; }
      dbo::Transaction tr(session_);
      auto mine = session_.me();
      if (!mine) return;
      auto m = mine.modify();
      m->name = name->text().toUTF8();
      m->bio = bio->text().toUTF8();
      m->photo = img;
      m->color = COLORS.at(color->currentIndex()).second;
      m->background = BACKGROUNDS.at(back->currentIndex()).second;
      m->shape = shape->currentIndex();
      info->setText("Profil disimpan.");
    });

    // Daftar tautan
    for (auto& link : linksOf(me)) linkEditor(p, link);

    auto add = p->addNew<Wt::WContainerWidget>();
    add->addStyleClass("card");
    auto title = input(add, "Judul tautan baru", "", 60);
    auto url = input(add, "https://...");
    auto addButton = button(add, "Tambah tautan");
    auto error = text(add, "");
    addButton->clicked().connect([=] {
      if (title->text().empty() || !validUrl(url->text().toUTF8()))
        { error->setText("Isi judul dan URL http/https."); return; }
      {
        dbo::Transaction tr(session_);
        auto mine = session_.me();
        if (!mine) return;
        auto all = linksOf(mine);
        auto l = std::make_unique<Link>();
        l->title = title->text().toUTF8();
        l->url = url->text().toUTF8();
        l->position = all.empty() ? 0 : all.back()->position + 1;
        l->owner = mine;
        session_.add(std::move(l));
      }
      refreshPage();
    });
  }

  std::vector<dbo::ptr<Link>> linksOf(const dbo::ptr<Profile>& owner) {
    dbo::collection<dbo::ptr<Link>> found = session_.find<Link>()
      .where("owner_id = ?").bind(owner.id()).orderBy("position").resultList();
    return {found.begin(), found.end()};
  }

  void linkEditor(Wt::WContainerWidget* p, const dbo::ptr<Link>& link) {
    const long long id = link.id();
    auto box = p->addNew<Wt::WContainerWidget>();
    box->addStyleClass("card");
    auto title = input(box, "Judul", link->title, 60);
    auto url = input(box, "URL", link->url);
    auto save = button(box, "Ubah");
    auto up = button(box, "Naik");
    auto down = button(box, "Turun");
    auto del = button(box, "Hapus");
    auto error = text(box, "");
    save->clicked().connect([=] {
      if (title->text().empty() || !validUrl(url->text().toUTF8()))
        { error->setText("Isi judul dan URL http/https."); return; }
      change(id, 0, title->text().toUTF8(), url->text().toUTF8());
    });
    up->clicked().connect([=] { change(id, -1); });
    down->clicked().connect([=] { change(id, 1); });
    del->clicked().connect([=] { change(id, 2); });
  }

  // action: 0 ubah, -1 naik, 1 turun, 2 hapus.
  // Tautan hanya dicari di daftar milik sendiri, jadi data orang lain aman.
  void change(long long id, int action,
              const std::string& title = "", const std::string& url = "") {
    {
      dbo::Transaction t(session_);
      auto mine = session_.me();
      if (!mine) return;
      auto all = linksOf(mine);
      auto it = std::find_if(all.begin(), all.end(),
                             [id](const dbo::ptr<Link>& l) { return l.id() == id; });
      if (it == all.end()) return;
      const int i = static_cast<int>(it - all.begin());
      if (action == 0) {
        it->modify()->title = title;
        it->modify()->url = url;
      } else if (action == 2) {
        it->remove();
      } else if (i + action >= 0 && i + action < static_cast<int>(all.size())) {
        auto other = all[i + action];
        const int a = (*it)->position, b = other->position;
        it->modify()->position = b;
        other.modify()->position = a;
      }
    }
    refreshPage();
  }

  void publicPage(Wt::WContainerWidget* p, const std::string& username) {
    dbo::Transaction t(session_);
    auto u = session_.users->findWithIdentity(
      Wt::Auth::Identity::LoginName, Wt::WString::fromUTF8(username));
    if (!u.isValid()) { text(p, "Halaman tidak ditemukan."); return; }
    auto profile = session_.users->find(u)->user();
    root()->setAttributeValue("style",
      "min-height:100vh;box-sizing:border-box;background:" + profile->background);
    const std::string radius =
      profile->shape == 0 ? "0" : profile->shape == 1 ? "12px" : "999px";
    const std::string style =
      "background:" + profile->color + ";border-radius:" + radius;

    if (validUrl(profile->photo)) {
      auto img = p->addNew<Wt::WImage>(Wt::WLink(profile->photo), "Foto profil");
      img->addStyleClass("avatar");
    }
    text(p, profile->name)->setAttributeValue("style", "font-size:26px;font-weight:700");
    text(p, profile->bio);

    for (auto& link : linksOf(profile)) {
      if (!validUrl(link->url)) continue;
      Wt::WLink target(link->url);
      target.setTarget(Wt::LinkTarget::NewWindow);
      auto a = p->addNew<Wt::WAnchor>(target);
      text(a, link->title);
      a->addStyleClass("btn wide");
      a->setAttributeValue("style", style);
      a->setAttributeValue("rel", "noopener noreferrer");
    }
    auto chat = button(p, "Chat di NOVA WAWA");
    chat->addStyleClass("wide");
    chat->setAttributeValue("style", style + ";width:100%");
    auto shown = text(p, "");
    const std::string id = std::to_string(profile.id());
    chat->clicked().connect([=] { shown->setText("ID pengguna NOVA WAWA: " + id); });
  }
};

int main(int argc, char** argv) {
  try {
    const char* url = std::getenv("DATABASE_URL");
    if (!url) throw std::runtime_error("DATABASE_URL belum diisi");

    auto verifier = std::make_unique<Wt::Auth::PasswordVerifier>();
    verifier->addHashFunction(std::make_unique<Wt::Auth::BCryptHashFunction>(12));
    passwords.setVerifier(std::move(verifier));
    passwords.setAttemptThrottlingEnabled(true);

    Wt::Dbo::FixedSqlConnectionPool pool(
      std::make_unique<Wt::Dbo::backend::Postgres>(url), 5);
    {
      Session session(pool);
      try { session.createTables(); }
      catch (const std::exception& e) { std::cerr << "createTables: " << e.what() << '\n'; }
      // Username unik dijamin oleh database
      dbo::Transaction t(session);
      session.execute("create unique index if not exists uq_identity "
                      "on auth_identity (provider, identity)");
    }

    Wt::WServer server(argc, argv, WTHTTP_CONFIGURATION);
    server.addEntryPoint(Wt::EntryPointType::Application,
      [&pool](const Wt::WEnvironment& env) {
        return std::make_unique<NovaApp>(env, pool);
      });
    server.run();
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
