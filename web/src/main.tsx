import React, { useState, useEffect, lazy, Suspense } from "react";
import { createRoot } from "react-dom/client";
import {
  ArrowUpRight,
  ArrowRight,
  X,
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
            <svg viewBox="0 0 48 48" aria-hidden="true">
              <rect
                x="3"
                y="4"
                width="42"
                height="40"
                rx="14"
                fill="currentColor"
              />
              <path
                d="M24 7 Q25 23 41 24 Q25 25 24 41 Q22 25 7 24 Q22 22 24 7"
                fill="#fff9ec"
              />
            </svg>
            Oat
          </a>
          {route === "/" && (
            <nav>
              <a href="#story">{t("漫画样刊", "Sample diary")}</a>
              <a href="#one">Oat One</a>
              <a href="#privacy">{t("隐私说明", "Privacy")}</a>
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
  const reader = React.useRef<HTMLDialogElement>(null);
  const position = (n: number) =>
    (n % 2 ? "100%" : "0%") + " " + (n >= 2 ? "100%" : "0%");
  const turn = (n: number) => set((p) => (p + n + 4) % 4);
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
      <section className="cover">
        <div className="landscape" />
        <div className="wrap coverText">
          <div className="eyebrow">
            <span className="wave" aria-hidden="true">
              {[5, 11, 19, 9, 15, 23, 12, 6].map((height, i) => (
                <i key={i} style={{ height }} />
              ))}
            </span>
            {t("声音漫画日记", "AUDIO COMIC DIARY")}
          </div>
          <h1>
            {t("把今天", "Your day,")}
            <br />
            {t("画成", "in ")}
            <em>
              {t("漫画", "comics")}
              <svg
                viewBox="0 0 210 22"
                preserveAspectRatio="none"
                aria-hidden="true"
              >
                <path d="M1 16Q92 -3 207 6Q217 9 202 10Q103 8 4 21Z" />
              </svg>
            </em>
          </h1>
          <p>
            {t(
              "录下一段声音，或写下几句话。",
              "Leave a voice note or a few lines.",
            )}
            <br />
            {t(
              "让 AI 把平凡的一天，画成你的私人漫画。",
              "Turn the little things into a private comic with AI.",
            )}
          </p>
          <div className="row">
            <a className="cta" href={go}>
              <Mic size={19} />
              {t("开始记录", "Start a diary")}
            </a>
            <a className="plain" href="#story">
              {t("读一篇漫画", "Read a story")}
              <ArrowRight size={17} />
            </a>
          </div>
        </div>
      </section>
      <section className="wrap comic" id="story">
        <div className="row between">
          <div className="serial">
            01 <span>/</span> {t("漫画样刊", "SAMPLE DIARY")}
          </div>
          <span className="stamp">
            08:17 AM　·　{t("街角咖啡店", "CORNER CAFÉ")}
          </span>
        </div>
        <h2>{t("还是老样子？", "The usual?")}</h2>
        <div className="strip">
          {lines.map((line, i) => (
            <button
              className="frame"
              key={i}
              onClick={() => {
                set(i);
                reader.current?.showModal();
              }}
            >
              <span
                className="scene"
                style={{ backgroundPosition: position(i) }}
              />
              <span className="caption">
                <i>0{i + 1}</i>
                {line}
              </span>
            </button>
          ))}
        </div>
        <dialog
          ref={reader}
          aria-label={t("漫画阅读器", "Comic reader")}
          onKeyDown={(e) => {
            if (e.key === "ArrowLeft") turn(-1);
            if (e.key === "ArrowRight") turn(1);
          }}
          onClick={(e) => {
            if (e.target === e.currentTarget) reader.current?.close();
          }}
        >
          <div className="read">
            <div className="row between">
              <b>Oat　/　0{page + 1} — 04</b>
              <button
                aria-label={t("关闭", "Close")}
                onClick={() => reader.current?.close()}
              >
                <X size={18} />
              </button>
            </div>
            <div
              className="scene"
              style={{ backgroundPosition: position(page) }}
            />
            <div className="row between">
              <button aria-label="Previous" onClick={() => turn(-1)}>
                <ChevronLeft />
              </button>
              <span aria-live="polite">{lines[page]}</span>
              <button aria-label="Next" onClick={() => turn(1)}>
                <ChevronRight />
              </button>
            </div>
          </div>
        </dialog>
        <small>
          {t(
            "点击画面放大阅读　·　原创样刊，实际生成的画风与分格会有变化",
            "Select a panel to read · Original sample. Generated art and layouts vary.",
          )}
        </small>
      </section>
      <section className="wrap split hardware" id="one">
        <div>
          <div className="kicker">
            <Move3d size={19} />{" "}
            {t("随身录音吊坠 · 试装版", "WEARABLE RECORDER · PROTOTYPE")}
          </div>
          <h2>Oat One</h2>
          <p>
            {t(
              "把声音戴在身上。连上吊坠的热点，录下两分钟的日常。下载 WAV，切回互联网，就能把它收进日记。",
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
