// THE SOUND MAP: every single patch in space, the alike ones close to each other

const FILTER_FAMILIES = [
  {name: "Low pass", colour: "series-1", has: mode => / POLE LOW$/.test(mode)},
  {name: "High pass", colour: "series-2", has: mode => / POLE HIGH$/.test(mode)},
  {name: "Band, notch, phase and mixed", colour: "series-3", has: () => true},
];
const familyOf = single => FILTER_FAMILIES.find(family => family.has(single.vcf.mode));

// Returns a function that stops the drawing
function drawMap(container, axes) {
  const singles = SIMILARITY.singles;
  let renderer;
  try {
    renderer = new THREE.WebGLRenderer({antialias: true, alpha: true});
  }
  catch (error) {
    container.replaceChildren(h("p", {class: "muted"}, "This browser cannot draw in 3D (no WebGL)."));
    return () => {};
  }
  renderer.setPixelRatio(Math.min(2, devicePixelRatio));
  container.replaceChildren(renderer.domElement);

  const scene = new THREE.Scene();
  const camera = new THREE.PerspectiveCamera(40, 1, 0.1, 100);
  scene.add(new THREE.AmbientLight(0xffffff, 1.6));
  const sun = new THREE.DirectionalLight(0xffffff, 2.2);
  sun.position.set(3, 8, 5);
  scene.add(sun);

  // The same scale on the three axes, so that distances can be compared
  const size = Math.max(...axes.flatMap(axis => axis.values.map(Math.abs)));
  const place = i => new THREE.Vector3(axes[0].values[i], axes[2].values[i], axes[1].values[i]).multiplyScalar(4 / size);
  const floor = Math.min(...singles.map((_, i) => place(i).y)) - 0.4;
  const grid = new THREE.GridHelper(8, 8, colour("axis"), colour("grid"));
  grid.position.y = floor;
  scene.add(grid);

  const ball = new THREE.SphereGeometry(0.085, 24, 16);
  const stems = [];
  const balls = singles.map((single, i) => {
    const mesh = new THREE.Mesh(ball, new THREE.MeshStandardMaterial({color: colour(familyOf(single).colour), roughness: 0.55}));
    mesh.position.copy(place(i));
    scene.add(mesh);
    stems.push(mesh.position.clone(), new THREE.Vector3(mesh.position.x, floor, mesh.position.z));
    return mesh;
  });
  scene.add(new THREE.LineSegments(new THREE.BufferGeometry().setFromPoints(stems),
    new THREE.LineBasicMaterial({color: colour("axis"), transparent: true, opacity: 0.45})));
  const tags = singles.map(single => h("span", {class: "tag"}, single.name.trim()));
  container.append(...tags);

  let [turn, tilt, distance] = [0.7, 0.42, 12];
  let isTurning = !matchMedia("(prefers-reduced-motion: reduce)").matches;
  let active = -1;
  let drag = null;
  let frame = 0;

  const toScreen = mesh => {
    const point = mesh.position.clone().project(camera);
    return {x: (point.x + 1) / 2 * container.clientWidth, y: (1 - point.y) / 2 * container.clientHeight, depth: point.z};
  };

  // The names of the closest patches first; one that would cover another is hidden
  const placeTags = () => {
    const points = balls.map(toScreen);
    const order = points.map((_, i) => i).sort((a, b) => (b === active) - (a === active) || points[a].depth - points[b].depth);
    const taken = [];
    for (const i of order) {
      const box = {x: points[i].x + 12, y: points[i].y - 8, width: singles[i].name.trim().length * 7.5 + 4, height: 15};
      const isFree = taken.every(other => box.x > other.x + other.width || other.x > box.x + box.width
        || box.y > other.y + other.height || other.y > box.y + box.height);
      tags[i].hidden = !isFree;
      if (isFree) {
        taken.push(box);
        tags[i].style.transform = `translate(${box.x}px, ${box.y}px)`;
      }
      tags[i].classList.toggle("active", i === active);
      balls[i].scale.setScalar(i === active ? 1.6 : 1);
    }
  };

  const resize = () => {
    renderer.setSize(container.clientWidth, container.clientHeight);
    camera.aspect = container.clientWidth / container.clientHeight;
    camera.updateProjectionMatrix();
  };
  const observer = new ResizeObserver(resize);
  observer.observe(container);
  resize();

  const draw = () => {
    frame = requestAnimationFrame(draw);
    if (isTurning) turn += 0.0015;
    camera.position.set(distance * Math.sin(turn) * Math.cos(tilt), distance * Math.sin(tilt), distance * Math.cos(turn) * Math.cos(tilt));
    camera.lookAt(0, floor / 4, 0);
    camera.updateMatrixWorld();
    placeTags();
    renderer.render(scene, camera);
  };
  draw();

  // The patch closest to the pointer, if it is near enough
  const nearest = event => {
    const frameBox = container.getBoundingClientRect();
    let [found, best] = [-1, 18];
    balls.forEach((mesh, i) => {
      const point = toScreen(mesh);
      const gap = Math.hypot(point.x - event.clientX + frameBox.left, point.y - event.clientY + frameBox.top);
      if (gap < best) [found, best] = [i, gap];
    });
    return found;
  };
  container.onpointerdown = event => {
    isTurning = false;
    drag = {x: event.clientX, y: event.clientY, hasMoved: false};
    container.setPointerCapture(event.pointerId);
  };
  container.onpointermove = event => {
    if (!drag) {
      active = nearest(event);
      container.style.cursor = active >= 0 ? "pointer" : "";
      return;
    }
    const [dx, dy] = [event.clientX - drag.x, event.clientY - drag.y];
    if (!drag.hasMoved && Math.hypot(dx, dy) < 4) return;
    turn -= dx * 0.006;
    tilt = Math.max(-0.2, Math.min(1.5, tilt + dy * 0.006));
    drag = {x: event.clientX, y: event.clientY, hasMoved: true};
  };
  container.onpointerup = event => {
    const wasClick = drag && !drag.hasMoved;
    drag = null;
    const found = wasClick ? nearest(event) : -1;
    if (found >= 0) location.hash = singleLink(singles[found].program);
  };
  container.onpointerleave = () => { active = -1; };
  container.onwheel = event => {
    event.preventDefault();
    isTurning = false;
    distance = Math.max(3, Math.min(24, distance * Math.exp(event.deltaY * 0.001)));
  };

  return () => {
    cancelAnimationFrame(frame);
    observer.disconnect();
    ball.dispose();
    renderer.dispose();
    renderer.forceContextLoss();
  };
}
