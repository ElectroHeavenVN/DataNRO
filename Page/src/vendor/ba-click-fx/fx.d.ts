export interface ClickPoint {
  x: number
  y: number
  pointerId: number
}

export class BAClickFX {
  constructor(options: Record<string, unknown>)
  pointerDown(point: ClickPoint): void
  pointerMove(point: ClickPoint): void
  pointerUp(pointerId: number): void
  pointerCancel(pointerId: number): void
  destroy(): void
}
