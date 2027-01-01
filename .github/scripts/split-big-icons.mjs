import fs from 'node:fs/promises'
import { createRequire } from 'node:module'
import path from 'node:path'

const require = createRequire(import.meta.url)
const sharp = require(process.env.SHARP_PATH || 'sharp')

const DEFAULT_ZOOM_LEVEL = 4
const MAX_SMALL_IMG_COORD = 256
const CONCURRENCY = 16

function parseArgs(argv) {
  let targetDir = 'Page/public/TeaMobi'
  let zoomLevel = DEFAULT_ZOOM_LEVEL
  let overwrite = false

  for (let i = 0; i < argv.length; i++) {
    const arg = argv[i]
    if (arg === '--overwrite') {
      overwrite = true
    } else if (arg === '--zoom' && i + 1 < argv.length) {
      zoomLevel = Number.parseInt(argv[++i], 10)
    } else if (!arg.startsWith('-')) {
      targetDir = arg
    }
  }

  if (!Number.isInteger(zoomLevel) || zoomLevel <= 0) {
    throw new Error(`Invalid zoom level: ${zoomLevel}`)
  }

  return { targetDir: path.resolve(targetDir), zoomLevel, overwrite }
}

async function fileExists(filePath) {
  try {
    await fs.access(filePath)
    return true
  } catch {
    return false
  }
}

async function loadBigImages(bigIconsDir) {
  const bigImages = new Map()
  let entries
  try {
    entries = await fs.readdir(bigIconsDir, { withFileTypes: true })
  } catch {
    return bigImages
  }

  await Promise.all(
    entries
      .filter((entry) => entry.isFile() && /^Big\d+\.png$/i.test(entry.name))
      .map(async (entry) => {
        const index = Number.parseInt(entry.name.slice(3, -4), 10)
        const filePath = path.join(bigIconsDir, entry.name)
        try {
          const { data, info } = await sharp(filePath)
            .ensureAlpha()
            .raw()
            .toBuffer({ resolveWithObject: true })
          bigImages.set(index, { data, info })
        } catch (err) {
          console.warn(`Failed to load ${filePath}: ${err.message}`)
        }
      }),
  )

  return bigImages
}

async function main() {
  const { targetDir, zoomLevel, overwrite } = parseArgs(process.argv.slice(2))
  const smallImgPath = path.join(targetDir, 'SmallImg.json')
  const bigIconsDir = path.join(targetDir, 'BigIcons')
  const iconsDir = path.join(targetDir, 'Icons')

  if (!(await fileExists(smallImgPath))) {
    console.log(`Skipping BigIcons split: ${smallImgPath} not found`)
    return
  }

  const smallImgs = JSON.parse(await fs.readFile(smallImgPath, 'utf8'))
  const bigImages = await loadBigImages(bigIconsDir)
  if (bigImages.size === 0) {
    console.log(`Skipping BigIcons split: no Big*.png found in ${bigIconsDir}`)
    return
  }

  await fs.mkdir(iconsDir, { recursive: true })

  let created = 0
  let skippedExisting = 0
  let skippedInvalid = 0
  const tasks = []

  for (let id = 0; id < smallImgs.length; id++) {
    const entry = smallImgs[id]
    if (!Array.isArray(entry) || entry.length < 5) {
      skippedInvalid++
      continue
    }

    const [bigIndex, rawX, rawY, rawW, rawH] = entry
    const bigImg = bigImages.get(bigIndex)
    if (
      !bigImg ||
      rawX < 0 ||
      rawY < 0 ||
      rawW <= 0 ||
      rawH <= 0 ||
      rawX >= MAX_SMALL_IMG_COORD ||
      rawY >= MAX_SMALL_IMG_COORD ||
      rawW >= MAX_SMALL_IMG_COORD ||
      rawH >= MAX_SMALL_IMG_COORD
    ) {
      skippedInvalid++
      continue
    }

    const left = rawX * zoomLevel
    const top = rawY * zoomLevel
    const width = rawW * zoomLevel
    const height = rawH * zoomLevel

    if (left + width > bigImg.info.width || top + height > bigImg.info.height) {
      skippedInvalid++
      continue
    }

    const outPath = path.join(iconsDir, `${id}.png`)
    if (!overwrite && (await fileExists(outPath))) {
      skippedExisting++
      continue
    }

    tasks.push({ bigImg, left, top, width, height, outPath })
  }

  let cursor = 0
  const workerCount = Math.min(CONCURRENCY, tasks.length)
  await Promise.all(
    Array.from({ length: workerCount }, async () => {
      while (cursor < tasks.length) {
        const task = tasks[cursor++]
        await sharp(task.bigImg.data, {
          raw: {
            width: task.bigImg.info.width,
            height: task.bigImg.info.height,
            channels: task.bigImg.info.channels,
          },
        })
          .extract({
            left: task.left,
            top: task.top,
            width: task.width,
            height: task.height,
          })
          .png()
          .toFile(task.outPath)
        created++
      }
    }),
  )

  console.log(
    `Split BigIcons complete: created=${created}, skippedExisting=${skippedExisting}, skippedInvalid=${skippedInvalid}`,
  )
}

main().catch((err) => {
  console.error(err)
  process.exit(1)
})
