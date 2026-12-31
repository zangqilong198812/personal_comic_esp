import { useEffect, useState } from "react";
import type { T } from "./main";
export function Recorder({ t }: { t: T }) {
  const [device, setDevice] = useState<{ last_upload: number | null } | null>(),
    [token, setToken] = useState(""),
    [busy, setBusy] = useState(false),
    [msg, say] = useState("");
  async function call(method: string) {
    if (
      method !== "GET" &&
      device &&
      !confirm(
        t(
          "旧密钥将立即失效，未同步的录音仍保留在卡上。继续吗？",
          "The old key will stop working. Pending clips stay on the card. Continue?",
        ),
      )
    )
      return;
    setBusy(true);
    say("");
    try {
      const res = await fetch("/api/device", { method });
      if (!res.ok) throw Error();
      const data = await res.json();
      setDevice(
        method === "GET"
          ? data.device
          : data.token
            ? { last_upload: null }
            : null,
      );
      setToken(data.token || "");
    } catch {
      say(t("设备设置失败，请重试。", "Please retry."));
    } finally {
      setBusy(false);
    }
  }
  useEffect(() => {
    void call("GET");
  }, []);
  return (
    <details className="recorder">
      <summary>{t("吊坠同步", "Recorder sync")}</summary>
      <p>
        {device?.last_upload
          ? t("最近同步 ", "Last upload ") +
            new Date(device.last_upload).toLocaleString()
          : device
            ? t("已签发密钥，等待上传", "Key issued · awaiting upload")
            : t(
                "只允许上传新录音，原件保留在卡上。",
                "Upload new clips only. Originals stay on the card.",
              )}
      </p>
      {token && (
        <>
          <p>
            {t(
              "密钥只显示这一次。复制后连接 Comic-Sense，打开 http://192.168.4.1 的「自动同步」，填家庭 Wi-Fi 和密钥。",
              "Copy this key now. Join Comic-Sense and enter home Wi-Fi and key under Auto sync at http://192.168.4.1.",
            )}
          </p>
          <input
            readOnly
            aria-label="Device key"
            value={token}
            onFocus={(e) => e.currentTarget.select()}
          />
          <button
            onClick={() =>
              navigator.clipboard.writeText(token).then(
                () => say(t("已复制", "Copied")),
                () => say(t("请手动复制", "Copy manually")),
              )
            }
          >
            {t("复制密钥", "Copy key")}
          </button>
        </>
      )}
      <button
        disabled={busy || device === undefined}
        onClick={() => call("POST")}
      >
        {device ? t("重置密钥", "Rotate key") : t("生成设备密钥", "Create key")}
      </button>
      {device && (
        <button disabled={busy} onClick={() => call("DELETE")}>
          {t("撤销授权", "Revoke")}
        </button>
      )}
      {msg && <p role="status">{msg}</p>}
    </details>
  );
}
