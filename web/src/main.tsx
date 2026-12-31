import React, { useState, useEffect, lazy, Suspense } from "react";
import { createRoot } from "react-dom/client";
import {
  ArrowUpRight,
  ArrowRight,
  BookOpen,
  Mic,
  Globe,
  Move3d,
  LogOut,
  ChevronLeft,
  ChevronRight,
} from "lucide-react";
import Journal from "./Journal";
import "./style.css";
const Model = lazy(() => import("./Model"));
type User = { name: string; email: string };
type Flags = { google: boolean; email: boolean };
const route = location.pathname;
function App() {
  const [en, language] = useState(localStorage.getItem("lang") === "en");
  const t = (a: string, b: string) => (en ? b : a);
  const [user, setUser] = useState<User | null>(null),
    [flags, setFlags] = useState<Flags>({ google: false, email: false }),
    [loaded, load] = useState(false);
  const [error, fail] = useState(false);
  useEffect(() => {
    document.documentElement.lang = en ? "en" : "zh-CN";
    document.title = t("Oat · 把今天画成漫画", "Oat · Your day in comics");
  }, [en]);
  useEffect(() => {
    Promise.all(
      ["/api/auth/get-session", "/api/providers"].map(async (url) => {
        const r = await fetch(url);
        if (!r.ok) throw Error();
        return r.json();
      }),
    )
      .then(([s, f]) => {
        setFlags(f);
        setUser(s?.user);
        load(true);
        if (route === "/journal" && !s?.user) location.replace("/login");
      })
      .catch(() => fail(true));
  }, []);
  const go = user ? "/journal" : "/signup";
  return (
    <>
      <header>
        <div className="wrap top">
          <a className="logo" href="/">
            ✦ Oat
          </a>
          {route === "/" && (
            <nav>
              <a href="#story">{t("样刊", "Sample")}</a>
              <a href="#one">Oat One</a>
              <a href="#privacy">{t("隐私", "Privacy")}</a>
            </nav>
          )}
          <div className="row">
            <button
              className="plain"
              onClick={() => {
                localStorage.setItem("lang", en ? "zh" : "en");
                language(!en);
              }}
            >
              <Globe size={16} />
              {en ? "中文" : "EN"}
            </button>
            {route === "/journal" && user ? (
              <button
                className="pill"
                onClick={async () => {
                  if ((await post("sign-out", {})).ok) location.replace("/");
                }}
              >
                <LogOut size={16} />
                {t("退出", "Sign out")}
              </button>
            ) : (
              <a className="pill" href={user ? go : "/login"}>
                {user ? t("我的日记", "My diary") : t("登录", "Sign in")}{" "}
                <ArrowUpRight size={16} />
              </a>
            )}
          </div>
        </div>
      </header>
      {route === "/" ? (
        <Landing {...{ t, en, go }} />
      ) : error ? (
        <p className="wrap">
          {t(
            "暂时无法连接，请刷新重试。",
            "Connection failed. Please refresh.",
          )}
        </p>
      ) : !loaded ? (
        <p className="wrap">…</p>
      ) : route === "/journal" ? (
        user && <Journal t={t} en={en} name={user.name} />
      ) : (
        <Auth t={t} flags={flags} />
      )}
    </>
  );
}
export type T = (a: string, b: string) => string;
function Landing({ t, en, go }: { t: T; en: boolean; go: string }) {
  const [page, set] = useState(0);
  const lines = [
    t(
      "每天上班前，我都经过街角这家咖啡店。",
      "Every morning I pass the café on the corner.",
    ),
    t(
      "今天还没开口，他就问我：“还是老样子？”",
      "Before I could order, he asked, “The usual?”",
    ),
    t("杯套上还有一颗小小的心。", "There was a tiny heart on the sleeve."),
    t(
      "原来被人记住，是这个味道。",
      "So this is what it tastes like to be remembered.",
    ),
  ];
  return (
    <main>
      <section className="wrap hero">
        <div>
          <div className="kicker">
            <i /> {t("声音漫画日记", "AUDIO COMIC DIARY")}　/　VOL. 01
          </div>
          <h1>
            {t("把今天，", "Your day,")}
            <br />
            {t("画成", "in ")}
            <em>{t("漫画", "comics")}</em>
            {t("。", ".")}
          </h1>
          <p>
            {t(
              "一段录音，几句随笔。把那些舍不得忘的小事，收进只属于你的漫画日记。",
              "Record a voice note or write a few lines. Turn the little things you want to remember into a private comic diary.",
            )}
          </p>
          <div className="row">
            <a className="cta" href={go}>
              <Mic size={20} />
              {t("开始记录", "Start a diary")}
            </a>
            <a className="plain" href="#story">
              <BookOpen size={19} />
              {t("翻阅样刊", "Read a sample")}
            </a>
          </div>
        </div>
        <figure>
          <a href="#story">
            <img
              src="/coffee.webp"
              alt={t(
                "街角咖啡店的四格漫画",
                "A four-panel story at the corner café",
              )}
            />
          </a>
          <figcaption>
            <b>01 / {t("还是老样子？", "The usual?")}</b>
            <span>08:17 AM　✦</span>
          </figcaption>
        </figure>
      </section>
      <div className="paper" id="story">
        <section className="wrap split">
          <div
            className="panel"
            role="img"
            aria-label={lines[page]}
            style={{
              backgroundPosition:
                (page % 2 ? "100%" : "0%") + " " + (page >= 2 ? "100%" : "0%"),
            }}
          />
          <div>
            <div className="kicker">SAMPLE DIARY　/　0{page + 1} — 04</div>
            <h2>{t("还是老样子？", "The usual?")}</h2>
            <p className="quote">{lines[page]}</p>
            <div className="row">
              <button aria-label="Previous" onClick={() => set((page + 3) % 4)}>
                <ChevronLeft />
              </button>
              <button aria-label="Next" onClick={() => set((page + 1) % 4)}>
                <ChevronRight />
              </button>
            </div>
            <small>
              {t(
                "原创示例 · 实际生成的画风与分格会有变化",
                "Original sample · Generated art and layouts vary.",
              )}
            </small>
          </div>
        </section>
      </div>
      <section className="wrap split hardware" id="one">
        <div>
          <div className="kicker">
            <Move3d size={19} />{" "}
            {t("随身录音吊坠 · 试装版", "WEARABLE RECORDER · PROTOTYPE")}
          </div>
          <h2>Oat One</h2>
          <p>
            {t(
              "拖动看看这枚吊坠。它能在自己的热点网页上录下两分钟声音。下载 WAV，切回互联网，再把它放进日记。",
              "Drag to explore. Record up to two minutes on the pendant’s Wi-Fi page. Download the WAV, reconnect to the internet, then add it to your diary.",
            )}
          </p>
          <a className="plain" href={go}>
            {t("没有吊坠？用手机就能开始", "Start with just your phone")}{" "}
            <ArrowRight size={18} />
          </a>
        </div>
        <Suspense fallback={<img width="100%" src="/oat.webp" alt="Oat One" />}>
          <Model en={en} />
        </Suspense>
      </section>
      <footer id="privacy">
        <div className="wrap">
          <div className="kicker">✦　PRIVATE BY DEFAULT</div>
          <h2>{t("你的故事，由你保管。", "Your stories stay yours.")}</h2>
          <p>
            {t(
              "保存的文字、声音和漫画存放在 Cloudflare，默认仅本人登录后可见。只有主动生成漫画时才调用 Workers AI。你可以随时删除整条日记。录音前，请先征得在场人的同意。",
              "Saved writing, recordings and art are stored on Cloudflare. They are private to your account. Workers AI runs only when you ask for a comic. Delete individual entries at any time. Ask permission before recording others.",
            )}
          </p>
          <a className="cta" href={go}>
            {t("写下第一篇", "Make your first entry")} <ArrowRight size={18} />
          </a>
        </div>
      </footer>
    </main>
  );
}
const post = (path: string, data: object) =>
  fetch("/api/auth/" + path, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(data),
  });
function Auth({ t, flags }: { t: T; flags: Flags }) {
  const signup = route === "/signup",
    forgot = route === "/forgot",
    reset = route === "/reset";
  const [msg, set] = useState(""),
    [busy, wait] = useState(false);
  const title = signup
    ? t("创建账号", "Create account")
    : forgot
      ? t("找回密码", "Forgot password")
      : reset
        ? t("设置新密码", "New password")
        : t("欢迎回来", "Welcome back");
  async function submit(e: React.FormEvent<HTMLFormElement>) {
    e.preventDefault();
    wait(true);
    set("");
    const { name, email, password } = Object.fromEntries(
      new FormData(e.currentTarget),
    );
    try {
      const r = await (forgot
        ? post("request-password-reset", {
            email,
            redirectTo: location.origin + "/reset",
          })
        : reset
          ? post("reset-password", {
              newPassword: password,
              token: new URLSearchParams(location.search).get("token"),
            })
          : post(signup ? "sign-up/email" : "sign-in/email", {
              email,
              password,
              ...(signup ? { name } : {}),
              callbackURL: "/journal",
            }));
      const body = await r.json();
      if (!r.ok)
        set(
          r.status === 429
            ? t("请稍后再试", "Try again later")
            : body.code === "EMAIL_NOT_VERIFIED"
              ? t("请查收验证邮件", "Check your inbox to verify your email")
              : signup
                ? t(
                    "注册失败，请检查邮箱是否已注册。",
                    "Could not sign up. Try signing in.",
                  )
                : reset
                  ? t(
                      "链接已失效，请重新申请。",
                      "This link expired. Request another.",
                    )
                  : t(
                      "请检查邮箱和密码后重试。",
                      "Check your email and password.",
                    ),
        );
      else if (forgot || (signup && flags.email))
        set(
          t(
            "请检查邮箱中的链接及垃圾邮件文件夹。",
            "Check your inbox and spam folder for a link.",
          ),
        );
      else location.assign(reset ? "/login" : "/journal");
    } catch {
      set(t("网络异常，请重试", "Connection failed. Try again."));
    } finally {
      wait(false);
    }
  }
  return (
    <main className="wrap auth">
      <div className="authArt" />
      <form onSubmit={submit}>
        <div className="kicker">✦　OAT JOURNAL</div>
        <h2>{title}</h2>
        {signup && (
          <label>
            {t("昵称", "Name")}
            <input name="name" autoComplete="name" required maxLength={48} />
          </label>
        )}
        {!reset && (
          <label>
            {t("邮箱", "Email")}
            <input name="email" type="email" autoComplete="email" required />
          </label>
        )}
        {!forgot && (
          <label>
            {t("密码 · 至少 10 位", "Password · 10+ characters")}
            <input
              name="password"
              type="password"
              autoComplete={
                signup || reset ? "new-password" : "current-password"
              }
              required
              minLength={10}
              maxLength={128}
            />
          </label>
        )}
        {signup && !flags.email && (
          <small>
            {t(
              "试用期暂未开通邮件找回，请妥善保存密码。",
              "Password recovery is not available yet. Save your password.",
            )}
          </small>
        )}
        <button disabled={busy} className="cta">
          {busy
            ? "…"
            : forgot
              ? t("发送重置链接", "Send reset link")
              : signup
                ? t("注册", "Sign up")
                : reset
                  ? t("保存", "Save")
                  : t("登录", "Sign in")}
          <ArrowRight size={18} />
        </button>
        {flags.google && !forgot && !reset && (
          <button
            type="button"
            onClick={async () => {
              const r = await post("sign-in/social", {
                provider: "google",
                callbackURL: "/journal",
              });
              const d = await r.json();
              if (d.url) location.assign(d.url);
              else set("Google OAuth error");
            }}
          >
            {t("使用 Google 继续", "Continue with Google")}
          </button>
        )}
        <p role="alert">{msg}</p>
        <div className="row">
          <a href={signup || forgot || reset ? "/login" : "/signup"}>
            {signup || forgot || reset
              ? t("返回登录", "Back to sign in")
              : t("创建账号", "Create account")}
          </a>
          {flags.email && !signup && !forgot && !reset && (
            <a href="/forgot">{t("忘记密码？", "Forgot password?")}</a>
          )}
        </div>
      </form>
    </main>
  );
}
createRoot(document.getElementById("root")!).render(<App />);
