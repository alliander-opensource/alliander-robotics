import L from "leaflet";

export function robotIcon(heading: number | null) {
  const heading_marker =
    heading !== null
      ? `<div class="waypoint-marker heading" style="transform: rotate(${heading}deg)"></div>`
      : "";

  const classes = ["waypoint-marker", "robot"].filter(Boolean).join(" ");

  return L.divIcon({
    className: "",
    html: `<div class="${classes}">${heading_marker}</div>`,
    iconAnchor: [12, 12],
  });
}
