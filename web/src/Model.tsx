import { useEffect, useRef, useState } from "react";
import * as T from "three";
import { GLTFLoader } from "three/examples/jsm/loaders/GLTFLoader.js";
import { OrbitControls } from "three/examples/jsm/controls/OrbitControls.js";
export default function Model({ en }: { en: boolean }) {
  const host = useRef<HTMLDivElement>(null);
  const [ready, setReady] = useState(false),
    [dark, setDark] = useState(false);
  const mats = useRef(new Set<T.MeshStandardMaterial>());
  useEffect(() => {
    const node = host.current!;
    let gl: T.WebGLRenderer;
    try {
      gl = new T.WebGLRenderer({ alpha: true, antialias: true });
    } catch {
      return;
    }
    const scene = new T.Scene(),
      cam = new T.PerspectiveCamera(34, 1, 0.01, 100);
    cam.position.set(1, 1.2, 4.45);
    const orbit = new OrbitControls(cam, gl.domElement);
    orbit.enablePan = orbit.enableZoom = false;
    const light = new T.DirectionalLight(0xfff5e8, 2.4);
    light.position.set(-3, 5, 4);
    scene.add(light, new T.HemisphereLight(0xfff8ef, 0xb1bdcc, 1.7));
    node.append(gl.domElement);
    gl.setPixelRatio(Math.min(devicePixelRatio, 2));
    function paint() {
      gl.render(scene, cam);
    }
    const ro = new ResizeObserver(() => {
      cam.aspect = node.clientWidth / node.clientHeight;
      cam.updateProjectionMatrix();
      gl.setSize(node.clientWidth, node.clientHeight);
      paint();
    });
    ro.observe(node);
    orbit.addEventListener("change", paint);
    let dead = false;
    new GLTFLoader().load(
      "/oat.glb",
      (g) => {
        if (dead) return;
        const box = new T.Box3().setFromObject(g.scene);
        const group = new T.Group();
        group.add(g.scene);
        g.scene.position.sub(box.getCenter(new T.Vector3()));
        group.scale.setScalar(
          (2.22 / box.getSize(new T.Vector3()).length()) * 1.25,
        );
        group.rotation.order = "ZXY";
        group.rotation.x = Math.PI / 2;
        group.rotation.z = 0.23;
        scene.add(group);
        group.traverse((m) => {
          if (m instanceof T.Mesh) mats.current.add(m.material);
        });
        paint();
        setReady(true);
      },
      undefined,
      () => gl.domElement.remove(),
    );
    node.addEventListener("color", paint);
    return () => {
      dead = true;
      ro.disconnect();
      node.removeEventListener("color", paint);
      orbit.dispose();
      gl.dispose();
      gl.domElement.remove();
      scene.traverse((m) => {
        if (m instanceof T.Mesh) m.geometry.dispose();
      });
      mats.current.forEach((m) => m.dispose());
      mats.current.clear();
    };
  }, []);
  return (
    <div className="viewer">
      <div
        ref={host}
        className="model"
        style={{ backgroundImage: ready ? "none" : "url(/oat.webp)" }}
      />
      {ready && (
        <button
          className="color"
          onClick={() => {
            mats.current.forEach((m) =>
              m.color.set(dark ? "#eedfc6" : "#424845"),
            );
            setDark(!dark);
            host.current?.dispatchEvent(new Event("color"));
          }}
        >
          {dark ? (en ? "Oat white" : "燕麦白") : en ? "Graphite" : "石墨黑"} ◐
        </button>
      )}
    </div>
  );
}
