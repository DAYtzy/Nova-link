create table public.links (
  id bigint generated always as identity primary key,
  user_id uuid not null default auth.uid() references auth.users on delete cascade,
  slug text not null unique check (slug ~ '^[A-Za-z0-9_-]{3,30}$'),
  url text not null check (url ~* '^https?://' and length(url) <= 2000),
  clicks bigint not null default 0,
  created_at timestamptz not null default now()
);
alter table public.links enable row level security;
create policy "lihat sendiri" on public.links for select using (user_id = auth.uid());
create policy "buat sendiri" on public.links for insert with check (user_id = auth.uid() and clicks = 0);
create policy "hapus sendiri" on public.links for delete using (user_id = auth.uid());

create function public.open_link(p_slug text) returns text
language sql security definer set search_path = public as $$
  update links set clicks = clicks + 1 where slug = p_slug returning url;
$$;
grant execute on function public.open_link(text) to anon, authenticated;
