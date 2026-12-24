#pragma once
#include <Wt/Dbo/Dbo.h>
#include <Wt/Dbo/SqlConnectionPool.h>
#include <Wt/Auth/Dbo/AuthInfo.h>
#include <Wt/Auth/Dbo/UserDatabase.h>
#include <Wt/Auth/Login.h>
#include <string>

namespace dbo = Wt::Dbo;
class Profile;

class Link {
public:
  std::string title, url;
  int position = 0, clicks = 0;
  bool hidden = false;
  dbo::ptr<Profile> owner;
  template <class A> void persist(A& a) {
    dbo::field(a, title, "title");
    dbo::field(a, url, "url");
    dbo::field(a, position, "position");
    dbo::field(a, clicks, "clicks");
    dbo::field(a, hidden, "hidden");
    dbo::belongsTo(a, owner, "owner", dbo::OnDeleteCascade);
  }
};

class Profile {
public:
  std::string name, bio, photo;
  std::string color = "#7c5cff", background = "#000000";
  int views = 0;
  int shape = 1;  // 0 kotak, 1 membulat, 2 pil
  dbo::collection<dbo::ptr<Link>> links;
  template <class A> void persist(A& a) {
    dbo::field(a, name, "name");
    dbo::field(a, bio, "bio");
    dbo::field(a, photo, "photo");
    dbo::field(a, color, "color");
    dbo::field(a, background, "background");
    dbo::field(a, shape, "shape");
    dbo::field(a, views, "views");
    dbo::hasMany(a, links, dbo::ManyToOne, "owner");
  }
};

using AuthInfo = Wt::Auth::Dbo::AuthInfo<Profile>;
using UserDatabase = Wt::Auth::Dbo::UserDatabase<AuthInfo>;

class Session : public dbo::Session {
public:
  explicit Session(dbo::SqlConnectionPool& pool) {
    setConnectionPool(pool);
    mapClass<Profile>("profile");
    mapClass<Link>("link");
    mapClass<AuthInfo>("auth_info");
    mapClass<AuthInfo::AuthIdentityType>("auth_identity");
    mapClass<AuthInfo::AuthTokenType>("auth_token");
    users = std::make_unique<UserDatabase>(*this);
  }
  // Profil milik pengguna yang sedang login (panggil di dalam Transaction)
  dbo::ptr<Profile> me() {
    if (!login.loggedIn()) return {};
    return users->find(login.user())->user();
  }
  std::unique_ptr<UserDatabase> users;
  Wt::Auth::Login login;
};
