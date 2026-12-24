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

using Choices = std::vector<std::pair<std::string, std::string>>;
static const Choices COLORS = {
  {"Ungu", "#6d4aff"}, {"Biru", "#2563eb"}, {"Hijau", "#15803d"}, {"Merah", "#b91c1c"},
  {"Merah muda", "#be185d"}, {"Jingga", "#c2410c"}, {"Grafit", "#27272a"}};
static const Choices BACKGROUNDS = {
  {"Hitam", "#000000"}, {"Biru malam", "#0b1026"}, {"Ungu gelap", "#1a0b2e"},
  {"Hijau gelap", "#071a12"}, {"Gradasi biru", "linear-gradient(170deg,#172554,#000)"},
  {"Gradasi ungu", "linear-gradient(170deg,#2e1065,#000)"}};
static const char* CSS[][2] = {
  {"*", "box-sizing:border-box"},
  {"body", "margin:0;background:#09090b;color:#fafafa;font:16px/1.5 system-ui,sans-serif"},
  {".page", "max-width:560px;margin:0 auto;padding:20px 16px 48px"},
  {".center", "text-align:center"},
  {".bar", "display:flex;justify-content:space-between;align-items:center;margin-bottom:28px"},
  {".brand", "font-weight:700;letter-spacing:-.02em;font-size:18px"},
  {"h1", "font-size:34px;line-height:1.15;letter-spacing:-.03em;margin:8px 0 10px"},
  {"h2", "font-size:13px;color:#a1a1aa;font-weight:600;margin:32px 0 10px"},
  {".muted", "color:#a1a1aa;font-size:14px;overflow-wrap:anywhere"},
  {".card", "background:#111113;border:1px solid #27272a;border-radius:14px;padding:16px;margin-bottom:12px"},
  {"input,select", "display:block;width:100%;margin:0 0 10px;padding:13px 14px;font-size:16px;"
   "background:#09090b;color:#fafafa;border:1px solid #3f3f46;border-radius:10px"},
  {"input:focus,select:focus", "outline:2px solid #6d4aff;border-color:transparent"},
  {"button,.btn", "display:inline-block;padding:11px 16px;margin:0 8px 8px 0;font-size:15px;"
   "font-weight:600;border:1px solid #3f3f46;border-radius:10px;background:transparent;"
   "color:#fafafa;cursor:pointer;text-decoration:none"},
  {".primary", "background:#6d4aff;border-color:#6d4aff"},
  {".full", "display:block;width:100%;margin:0 0 10px;text-align:center;overflow-wrap:anywhere"},
  {".danger", "color:#f87171"},
  {".stats", "display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin-top:16px"},
  {".stat", "border:1px solid #27272a;border-radius:12px;padding:10px 4px;text-align:center"},
  {".stat b", "display:block;font-size:22px"},
  {".avatar", "width:96px;height:96px;border-radius:50%;object-fit:cover;border:2px solid #3f3f46"},
};

static bool validUrl(const std::string& u) {
  static const std::regex re(R"(^https?://[^\s"'<>\\]+$)", std::regex::icase);
  return u.size() <= 500 && std::regex_match(u, re);
}

class NovaApp : public Wt::WApplication {
public:
  NovaApp(const Wt::WEnvironment& env, dbo::SqlConnectionPool& pool)
    : Wt::WApplication(env), session_(pool) {
    setTitle("Nova Link");
    for (auto& r : CSS) styleSheet().addRule(r[0], r[1]);
    internalPathChanged().connect(this, &NovaApp::render);
    render();
  }

private:
  Session session_;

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
  static Wt::WContainerWidget* box(Wt::WContainerWidget* p, const std::string& cls) {
    auto c = p->addNew<Wt::WContainerWidget>();
    c->addStyleClass(cls);
    return c;
  }
  static Wt::WText* label(Wt::WContainerWidget* p, const std::string& s, const std::string& cls) {
    auto t = text(p, s);
    t->addStyleClass(cls);
    return t;
  }
  static void heading(Wt::WContainerWidget* p, const std::string& s, const char* tag) {
    auto c = p->addNew<Wt::WContainerWidget>();
    auto t = c->addNew<Wt::WText>(Wt::WString::fromUTF8(s), Wt::TextFormat::Plain);
    c->setHtmlTagName(tag);
    t->setInline(true);
  }
  void searchBox(Wt::WContainerWidget* p) {
    heading(p, "Cari profil", "h2");
    auto card = box(p, "card");
    auto q = input(card, "Username", "", 24);
    auto b = button(card, "Lihat profil");
    b->clicked().connect([=] {
      const std::string name = q->text().toUTF8();
      if (std::regex_match(name, std::regex("^[a-z0-9_]{3,24}$"))) {
        go("/u/" + name);
        refreshPage();
      }
    });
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
    label(box(p, "bar"), "Nova Link", "brand");
    heading(p, "Satu alamat untuk semua tautanmu.", "h1");
    label(p, "Buat halaman profil dalam beberapa menit. Bagian dari NOVA WAWA.", "muted");
    heading(p, "Akun", "h2");
    auto card = box(p, "card");
    auto user = input(card, "Username (a-z, 0-9, _)", "", 24);
    auto pass = input(card, "Kata sandi (8-72 karakter)", "", 72);
    pass->setEchoMode(Wt::EchoMode::Password);
    auto masuk = button(card, "Masuk");
    masuk->addStyleClass("primary full");
    auto daftar = button(card, "Buat akun baru");
    daftar->addStyleClass("full");
    auto msg = label(card, "", "muted");
    heading(p, "Yang bisa kamu lakukan", "h2");
    const char* features[][2] = {
      {"Kelola tautan", "Tambah, ubah, urutkan, atau sembunyikan kapan saja."},
      {"Atur tampilan", "Pilih warna, latar, dan bentuk tombol."},
      {"Pantau hasil", "Lihat jumlah kunjungan dan klik tiap tautan."}};
    for (auto& f : features) {
      auto row = box(p, "card");
      text(row, f[0]);
      label(row, f[1], "muted");
    }
    searchBox(p);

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

    me.reread();
    auto bar = box(p, "bar");
    label(bar, "Nova Link", "brand");
    button(bar, "Keluar")->clicked().connect([=] {
      session_.login.logout();
      go("/");
      refreshPage();
    });
    heading(p, "Halo, " + me->name, "h1");
    label(p, "Alamat publik: " + makeAbsoluteUrl(bookmarkUrl("/u/" + username)), "muted");
    auto view = p->addNew<Wt::WAnchor>(
      Wt::WLink(Wt::LinkType::InternalPath, "/u/" + username));
    view->setText("Lihat halaman publik");
    view->addStyleClass("btn primary full");

    auto links = linksOf(me);
    int active = 0, clicks = 0;
    for (auto& l : links) {
      l.reread();
      active += l->hidden ? 0 : 1;
      clicks += l->clicks;
    }
    auto stats = box(p, "stats");
    const std::pair<const char*, int> numbers[] = {
      {"Tautan", static_cast<int>(links.size())}, {"Aktif", active},
      {"Kunjungan", me->views}, {"Klik", clicks}};
    for (auto& n : numbers) {
      auto s = box(stats, "stat");
      s->addNew<Wt::WText>("<b>" + std::to_string(n.second) + "</b>");
      label(s, n.first, "muted");
    }

    heading(p, "Tautan baru", "h2");
    auto add = box(p, "card");
    auto title = input(add, "Judul, contoh: Instagram", "", 60);
    auto url = input(add, "https://...");
    auto addButton = button(add, "Tambah tautan");
    addButton->addStyleClass("primary full");
    auto error = label(add, "", "muted");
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

    heading(p, "Tautan kamu", "h2");
    if (links.empty()) label(p, "Belum ada tautan. Tambahkan yang pertama di atas.", "muted");
    for (auto& link : links) linkEditor(p, link);

    heading(p, "Profil dan tampilan", "h2");
    auto card = box(p, "card");
    auto name = input(card, "Nama", me->name, 60);
    auto bio = input(card, "Deskripsi", me->bio, 160);
    auto photo = input(card, "URL foto (https://...)", me->photo);
    auto color = card->addNew<Wt::WComboBox>();
    auto back = card->addNew<Wt::WComboBox>();
    auto shape = card->addNew<Wt::WComboBox>();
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
    auto save = button(card, "Simpan perubahan");
    save->addStyleClass("primary full");
    auto info = label(card, "", "muted");
    save->clicked().connect([=] {
      const std::string img = photo->text().toUTF8();
      if (!img.empty() && !validUrl(img))
        { info->setText("URL foto harus http atau https."); return; }
      dbo::Transaction tr(session_);
      auto mine = session_.me();
      if (!mine) return;
      mine.reread();
      auto m = mine.modify();
      m->name = name->text().toUTF8();
      m->bio = bio->text().toUTF8();
      m->photo = img;
      m->color = COLORS.at(color->currentIndex()).second;
      m->background = BACKGROUNDS.at(back->currentIndex()).second;
      m->shape = shape->currentIndex();
      info->setText("Perubahan disimpan.");
    });

    heading(p, "Ganti kata sandi", "h2");
    auto safe = box(p, "card");
    auto old = input(safe, "Kata sandi lama", "", 72);
    auto fresh = input(safe, "Kata sandi baru (8-72 karakter)", "", 72);
    old->setEchoMode(Wt::EchoMode::Password);
    fresh->setEchoMode(Wt::EchoMode::Password);
    auto change_ = button(safe, "Ganti kata sandi");
    auto result = label(safe, "", "muted");
    change_->clicked().connect([=] {
      const std::size_t n = fresh->text().toUTF8().size();
      if (n < 8 || n > 72) { result->setText("Kata sandi harus 8-72 karakter."); return; }
      dbo::Transaction tr(session_);
      if (!session_.login.loggedIn() || passwords.verifyPassword(session_.login.user(), old->text())
            != Wt::Auth::PasswordResult::PasswordValid)
        { result->setText("Kata sandi lama salah, atau terlalu sering dicoba."); return; }
      passwords.updatePassword(session_.login.user(), fresh->text());
      old->setText("");
      fresh->setText("");
      result->setText("Kata sandi diganti.");
    });
  }

  std::vector<dbo::ptr<Link>> linksOf(const dbo::ptr<Profile>& owner) {
    dbo::collection<dbo::ptr<Link>> found = session_.find<Link>()
      .where("owner_id = ?").bind(owner.id()).orderBy("position").resultList();
    return {found.begin(), found.end()};
  }

  void linkEditor(Wt::WContainerWidget* p, const dbo::ptr<Link>& link) {
    const long long id = link.id();
    auto card = box(p, "card");
    label(card, std::to_string(link->clicks) + " klik"
          + (link->hidden ? ", disembunyikan" : ""), "muted");
    auto title = input(card, "Judul", link->title, 60);
    auto url = input(card, "URL", link->url);
    auto save = button(card, "Simpan");
    auto up = button(card, "Naik");
    auto down = button(card, "Turun");
    auto hide = button(card, link->hidden ? "Tampilkan" : "Sembunyikan");
    auto del = button(card, "Hapus");
    del->addStyleClass("danger");
    auto error = label(card, "", "muted");
    save->clicked().connect([=] {
      if (title->text().empty() || !validUrl(url->text().toUTF8()))
        { error->setText("Isi judul dan URL http/https."); return; }
      change(id, 0, title->text().toUTF8(), url->text().toUTF8());
    });
    up->clicked().connect([=] { change(id, -1); });
    down->clicked().connect([=] { change(id, 1); });
    hide->clicked().connect([=] { change(id, 3); });
    del->clicked().connect([=] {   // klik dua kali agar tidak terhapus tak sengaja
      if (del->text() == "Yakin hapus?") change(id, 2);
      else del->setText("Yakin hapus?");
    });
  }

  // action: 0 ubah, -1 naik, 1 turun, 2 hapus, 3 sembunyikan.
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
      it->reread();
      if (action == 3) {
        it->modify()->hidden = !(*it)->hidden;
      } else if (action == 0) {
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
    p->addStyleClass("center");
    if (!u.isValid()) {
      text(p, "Halaman tidak ditemukan.");
      searchBox(p);
      return;
    }
    auto profile = session_.users->find(u)->user();
    root()->setAttributeValue("style",
      "min-height:100vh;box-sizing:border-box;background:" + profile->background);
    session_.execute("update profile set views = views + 1 where id = ?")
      .bind(profile.id()).run();
    const std::string radius =
      profile->shape == 0 ? "0" : profile->shape == 1 ? "12px" : "999px";
    const std::string style =
      "background:" + profile->color + ";border-radius:" + radius;

    if (validUrl(profile->photo)) {
      auto img = p->addNew<Wt::WImage>(Wt::WLink(profile->photo), "Foto profil");
      img->addStyleClass("avatar");
    }
    heading(p, profile->name, "h1");
    label(p, profile->bio, "muted");
    box(p, "bar");

    for (auto& link : linksOf(profile)) {
      if (link->hidden || !validUrl(link->url)) continue;
      Wt::WLink target(link->url);
      target.setTarget(Wt::LinkTarget::NewWindow);
      auto a = p->addNew<Wt::WAnchor>(target);
      text(a, link->title);
      a->addStyleClass("btn full");
      const long long id = link.id();
      a->clicked().connect([this, id] {
        dbo::Transaction tr(session_);
        session_.execute("update link set clicks = clicks + 1 where id = ?").bind(id).run();
      });
      a->setAttributeValue("style", style);
      a->setAttributeValue("rel", "noopener noreferrer");
    }
    auto chat = button(p, "Chat di NOVA WAWA");
    chat->addStyleClass("full");
    chat->setAttributeValue("style", style);
    auto shown = label(p, "", "muted");
    auto home = p->addNew<Wt::WAnchor>(Wt::WLink(Wt::LinkType::InternalPath, "/"));
    home->setText("Buat halamanmu di Nova Link");
    home->addStyleClass("muted");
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
      // Kolom baru untuk database yang sudah ada
      for (const char* sql : {
             "alter table profile add column if not exists views integer not null default 0",
             "alter table link add column if not exists clicks integer not null default 0",
             "alter table link add column if not exists hidden boolean not null default false"}) {
        dbo::Transaction tr(session);
        session.execute(sql).run();
      }
      // Username unik dijamin oleh database
      dbo::Transaction t(session);
      session.execute("create unique index if not exists uq_identity "
                      "on auth_identity (provider, identity)").run();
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
