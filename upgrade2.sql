alter table public.links add column active boolean not null default true;

revoke update on public.links from anon, authenticated;
grant update (url, active) on public.links to authenticated;
create policy "ubah sendiri" on public.links for update using (user_id = auth.uid()) with check (user_id = auth.uid());

create table public.click_log (
  link_id bigint not null references public.links on delete cascade,
  at timestamptz not null default now()
);
alter table public.click_log enable row level security;
create policy "log sendiri" on public.click_log for select
  using (exists (select 1 from public.links l where l.id = link_id and l.user_id = auth.uid()));

create or replace function public.open_link(p_slug text) returns text
language sql security definer set search_path = public as $$
  with hit as (
    update links set clicks = clicks + 1
    where slug = p_slug and active and (expires_at is null or expires_at > now())
    returning id, url
  ), log as (insert into click_log (link_id) select id from hit)
  select url from hit;
$$;
