alter table public.links add column expires_at timestamptz;

create table public.admins (user_id uuid primary key references auth.users on delete cascade);
alter table public.admins enable row level security;

create function public.is_admin() returns boolean
language sql security definer set search_path = public as $$
  select exists (select 1 from admins where user_id = auth.uid());
$$;

create policy "admin lihat semua" on public.links for select using (public.is_admin());
create policy "admin hapus semua" on public.links for delete using (public.is_admin());

create or replace function public.open_link(p_slug text) returns text
language sql security definer set search_path = public as $$
  update links set clicks = clicks + 1
  where slug = p_slug and (expires_at is null or expires_at > now())
  returning url;
$$;

-- Jadikan akunmu admin (ganti email, jalankan setelah daftar):
-- insert into public.admins select id from auth.users where email = 'email@kamu.com';
