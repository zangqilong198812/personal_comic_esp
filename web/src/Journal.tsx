import { Recorder } from "./Recorder";
import { useState, useEffect, useRef } from "react";
import {
  ChevronLeft,
  ChevronRight,
  Mic,
  Square,
  Trash2,
  Upload,
  Download,
  Stars,
  Plus,
  X,
} from "lucide-react";
import type { T } from "./main";
interface Entry {
  id: string;
  day: string;
  title: string;
  note: string;
  audio: string | null;
  comic: number;
}
const iso = (d: Date) =>
  [
    d.getFullYear(),
    String(d.getMonth() + 1).padStart(2, "0"),
    String(d.getDate()).padStart(2, "0"),
  ].join("-");
const today = () => iso(new Date());
function Audio({ file }: { file: string | File }) {
  const [url, set] = useState("");
  const [requested, request] = useState(false);
  const [failed, fail] = useState(false);
  useEffect(() => {
    if (typeof file === "string" && !requested) return;
    const ctl = new AbortController();
    let link = "";
    const read = async () => {
      const blob =
        typeof file === "string"
          ? await fetch(file, { signal: ctl.signal }).then((r) => {
              if (!r.ok) throw Error();
              return r.blob();
            })
          : file;
      if (!ctl.signal.aborted) {
        link = URL.createObjectURL(blob);
        set(link);
      }
    };
    read().catch(() => {
      if (!ctl.signal.aborted) {
        fail(true);
        request(false);
      }
    });
    return () => {
      ctl.abort();
      if (link) URL.revokeObjectURL(link);
    };
  }, [file, requested]);
  if (typeof file === "string" && !url)
    return (
      <button
        className="plain"
        disabled={requested}
        onClick={() => request(true)}
      >
        <Download size={16} />{" "}
        {requested ? "…" : failed ? "重试 / Retry" : "载入录音 / Load audio"}
      </button>
    );
  return <audio controls src={url || undefined} />;
}
export default function Journal({
  t,
  en,
  name,
}: {
  t: T;
  en: boolean;
  name: string;
}) {
  const [entries, list] = useState<Entry[]>([]),
    [day, pick] = useState(today),
    [msg, say] = useState(""),
    [busy, wait] = useState(false);
  const [file, attach] = useState<File>(),
    [recording, rec] = useState(false),
    [seconds, tick] = useState(0),
    [drawing, draw] = useState("");
  const ref = useRef<MediaRecorder | null>(null);
  const month = day.slice(0, 7),
    first = new Date(month + "-01T12:00:00");
  const dates = new Date(
    first.getFullYear(),
    first.getMonth() + 1,
    0,
  ).getDate();
  const shown = entries.filter((r) => r.day === day);
  const err = t("操作失败，请稍后重试。", "Please try again.");
  async function api(path = "", method = "GET", body?: FormData) {
    const res = await fetch("/api/entries" + path, { method, body });
    if (res.status === 401) location.assign("/login");
    const data = await res.json();
    if (!res.ok) throw Error(data.error);
    return data;
  }
  const refresh = async () => list(await api());
  useEffect(() => {
    refresh().catch(() => say(err));
    return () => {
      ref.current?.stream.getTracks().forEach((x) => x.stop());
    };
  }, []);
  useEffect(() => {
    if (!recording) return;
    const start = Date.now();
    const id = setInterval(() => {
      let n = Math.floor((Date.now() - start) / 1000);
      tick(n);
      if (n >= 120 && ref.current?.state === "recording") ref.current.stop();
    }, 300);
    return () => clearInterval(id);
  }, [recording]);
  function select(f?: File) {
    if (f && f.size > 8388608) {
      say(t("文件超过 8 MB", "File exceeds 8 MB"));
      return;
    }
    say("");
    attach(f);
  }
  async function record() {
    if (recording) {
      ref.current?.stop();
      return;
    }
    let stream: MediaStream | undefined;
    try {
      stream = await navigator.mediaDevices.getUserMedia({ audio: true });
      const m = new MediaRecorder(stream, { audioBitsPerSecond: 96000 });
      ref.current = m;
      const chunks: Blob[] = [];
      m.ondataavailable = (e) => chunks.push(e.data);
      m.onstop = () => {
        m.stream.getTracks().forEach((x) => x.stop());
        rec(false);
        const type = m.mimeType || chunks[0]?.type || "audio/webm";
        select(
          new File(chunks, "Oat." + (type.includes("mp4") ? "m4a" : "webm"), {
            type,
          }),
        );
      };
      m.start();
      tick(0);
      rec(true);
    } catch {
      stream?.getTracks().forEach((x) => x.stop());
      say(
        t(
          "无法使用麦克风，请允许访问或上传录音。",
          "Allow microphone access or upload a file.",
        ),
      );
    }
  }
  async function save(e: React.FormEvent<HTMLFormElement>) {
    e.preventDefault();
    const f = e.currentTarget,
      body = new FormData(f);
    if (!file && !String(body.get("note")).trim())
      return say(t("请写几句话或添加一段声音。", "Add a note or audio first."));
    body.set("day", day);
    if (file) body.set("audio", file);
    wait(true);
    say("");
    try {
      await api("", "POST", body);
      f.reset();
      attach(undefined);
      await refresh();
    } catch (e) {
      say(
        String(e).includes("format")
          ? t(
              "请使用 WAV、MP3、M4A、OGG 或 WebM。",
              "Use WAV, MP3, M4A, OGG or WebM.",
            )
          : String(e).includes("full")
            ? t("已达 100 条上限", "100 entry limit reached")
            : err,
      );
    } finally {
      wait(false);
    }
  }
  async function action(row: Entry, remove = false) {
    if (
      !confirm(
        remove
          ? t(
              "永久删除这条日记、录音和漫画？",
              "Permanently delete this entry, audio and comic?",
            )
          : t(
              "将日记文字交给 Cloudflare Workers AI 绘制漫画。若没有文字，将先转写录音。继续？",
              "Send this note to Cloudflare Workers AI to illustrate it? If blank, your recording will be transcribed first.",
            ),
      )
    )
      return;
    draw(row.id);
    say("");
    try {
      await api(
        "/" + row.id + (remove ? "" : "/draw"),
        remove ? "DELETE" : "POST",
      );
    } catch (e) {
      say(
        String(e).includes("quota")
          ? t("今天的 5 次试用已用完，明天再来。", "Daily trial limit reached.")
          : String(e).includes("silent")
            ? t("没有识别到人声。", "No speech detected.")
            : t(
                "操作未完成，请刷新后重试。",
                "Could not finish. Refresh and try again.",
              ),
      );
    } finally {
      draw("");
      await refresh().catch(() => say(err));
    }
  }
  const shift = (n: number) =>
    pick(iso(new Date(first.getFullYear(), first.getMonth() + n, 1)));
  return (
    <main className="wrap diary">
      <aside>
        <div className="kicker">✦　{t("私人日记", "PRIVATE DIARY")}</div>
        <h2>{name}</h2>
        <Recorder t={t} />
        <div className="row between">
          <button aria-label="Previous month" onClick={() => shift(-1)}>
            <ChevronLeft />
          </button>
          <b>{month}</b>
          <button aria-label="Next month" onClick={() => shift(1)}>
            <ChevronRight />
          </button>
        </div>
        <div className="calendar">
          {(en ? "SMTWTFS" : "日一二三四五六").split("").map((c, i) => (
            <small key={i}>{c}</small>
          ))}
          {Array.from({ length: dates }, (_, i) => {
            const value = month + "-" + String(i + 1).padStart(2, "0");
            return (
              <button
                key={value}
                style={i === 0 ? { gridColumnStart: first.getDay() + 1 } : {}}
                className={
                  (day === value ? "sel " : "") +
                  (entries.some((r) => r.day === value) ? "marked" : "")
                }
                onClick={() => pick(value)}
              >
                {i + 1}
              </button>
            );
          })}
        </div>
        <button className="plain" onClick={() => pick(today())}>
          {t("回到今天", "Today")}
        </button>
        <h3>
          {t("最近记录", "Recent entries")} · {entries.length}/100
        </h3>
        {entries.slice(0, 6).map((row) => (
          <button key={row.id} className="recent" onClick={() => pick(row.day)}>
            {row.day.slice(5)}　{row.title}
          </button>
        ))}
      </aside>
      <div className="feed">
        <div className="row between">
          <h2>{day}</h2>
          <span>
            {shown.length} {t("篇", "entries")}
          </span>
        </div>
        <form onSubmit={save} className="sheet">
          <input
            name="title"
            aria-label="Title"
            placeholder={t("给今天起个标题", "Give today a title")}
            maxLength={80}
            required
          />
          <textarea
            name="note"
            aria-label="Note"
            rows={4}
            maxLength={4000}
            placeholder={t(
              "发生了什么？写几句，或添加录音。",
              "What happened? Write a note or add a recording.",
            )}
          />
          {file && (
            <>
              <div className="row">
                {file.name}
                <button
                  type="button"
                  aria-label="Remove audio"
                  onClick={() => attach(undefined)}
                >
                  <X size={16} />
                </button>
              </div>
              <Audio file={file} />
            </>
          )}
          <div className="row tools">
            <button type="button" disabled={busy || !!file} onClick={record}>
              {recording ? (
                <>
                  <Square size={15} />
                  {seconds}s
                </>
              ) : (
                <>
                  <Mic size={17} />
                  {t("录音", "Record")}
                </>
              )}
            </button>
            <label className="upload">
              <Upload size={17} />
              {t("上传", "Upload")}
              <input
                type="file"
                disabled={busy || recording}
                accept="audio/*,.wav,.m4a"
                onChange={(e) => {
                  select(e.target.files?.[0]);
                  e.target.value = "";
                }}
              />
            </label>
            <button className="cta" disabled={busy || recording}>
              <Plus size={17} />
              {busy ? "…" : t("保存", "Save")}
            </button>
          </div>
          <small>
            {t(
              "录音上限 120 秒 · 文件 ≤ 8 MB · 请经同意后录音。保存后可选择生成漫画。",
              "Record up to 120s with consent · 8 MB per file. Save before illustrating.",
            )}
          </small>
        </form>
        <p role="alert">{msg}</p>
        {shown.map((row) => (
          <article key={row.id} className="sheet">
            <div className="row between">
              <h3>{row.title}</h3>
              <button
                aria-label="Delete"
                disabled={!!drawing}
                onClick={() => action(row, true)}
              >
                <Trash2 size={17} />
              </button>
            </div>
            {row.note && <p>{row.note}</p>}
            {row.audio && <Audio file={"/api/entries/" + row.id + "/audio"} />}
            {row.comic ? (
              <>
                <img
                  width="100%"
                  src={"/api/entries/" + row.id + "/comic"}
                  alt={row.title}
                />
                <a
                  className="plain"
                  download="Oat.jpg"
                  href={"/api/entries/" + row.id + "/comic"}
                >
                  <Download size={18} />
                  {t("下载漫画", "Download comic")}
                </a>
              </>
            ) : (
              <button disabled={!!drawing} onClick={() => action(row)}>
                <Stars size={18} />
                {drawing === row.id
                  ? t("处理中…", "Working…")
                  : t("生成漫画", "Draw comic")}
              </button>
            )}
          </article>
        ))}
        <small>
          {t(
            "AI 试用全站每天共 5 次。优先用文字生成，只有纯录音日记才会转写。",
            "5 AI attempts per day across this site. Only audio-only entries are transcribed.",
          )}
        </small>
      </div>
    </main>
  );
}
