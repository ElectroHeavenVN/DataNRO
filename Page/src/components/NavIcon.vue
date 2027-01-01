<script setup lang="ts">
import { computed } from 'vue'
import type { PageId } from '../pages'

const props = defineProps<{
  name: PageId
}>()

const iconUrls = import.meta.glob('../assets/nav-icons/*.png', {
  eager: true,
  query: '?url',
  import: 'default',
}) as Record<string, string>

const iconUrl = computed(() => iconUrls[`../assets/nav-icons/${props.name}.png`])
</script>

<template>
  <img :src="iconUrl" :alt="name" />
  <!-- <svg viewBox="0 0 64 64" aria-hidden="true" stroke-linejoin="round" stroke-linecap="round">
    <linearGradient :id="fill" x2=".85" y2="1">
      <stop stop-color="#a2efff" />
      <stop offset="1" stop-color="#36b7ed" />
    </linearGradient>
    <g stroke="#467a99" stroke-width="2.5">
      <template v-if="name === 'items'">
        <path d="M9 22 32 10l23 12v22L32 56 9 44z" fill="#fff" />
        <path d="M9 22 32 10l23 12-23 12z" :fill="`url(#${fill})`" />
        <path d="M32 34v22M20 16l23 12v9" fill="none" />
      </template>
      <template v-else-if="name === 'skills'">
        <circle cx="32" cy="32" r="23" fill="#fff" />
        <circle cx="32" cy="32" r="17" :fill="`url(#${fill})`" stroke="none" />
        <path d="M36 11 19 36h11l-3 17 18-26H34z" fill="#ffd340" />
      </template>
      <template v-else-if="name === 'itemOptions'">
        <path d="M9 12h46v40H9z" fill="#fff" />
        <path d="M17 23h30M17 32h30M17 41h30" stroke="#8fb9cc" />
        <g :fill="`url(#${fill})`">
          <circle cx="25" cy="23" r="5" />
          <circle cx="40" cy="32" r="5" />
          <circle cx="29" cy="41" r="5" />
        </g>
      </template>
      <template v-else-if="name === 'npcs'">
        <path d="M11 54c0-12 9-18 21-18s21 6 21 18z" :fill="`url(#${fill})`" />
        <circle cx="32" cy="22" r="12" fill="#fff" />
        <path d="M20 21c2-13 22-13 24 0-6 0-9-2-12-5-3 3-6 5-12 5z" :fill="`url(#${fill})`" />
      </template>
      <template v-else-if="name === 'mobs'">
        <path d="M14 24 10 8l13 8M50 24l4-16-13 8" fill="#fff" />
        <path
          d="M32 14c13 0 21 9 21 21S44 55 32 55 11 47 11 35s8-21 21-21z"
          :fill="`url(#${fill})`"
        />
        <path d="m19 29 9 5m17-5-9 5" fill="none" stroke="#fff" stroke-width="4" />
        <path d="M21 43h22l-4 6-4-4-3 4-3-4-4 4z" fill="#fff" />
      </template>
      <template v-else>
        <path d="m8 16 16-6 16 6 16-6v38l-16 6-16-6-16 6z" fill="#fff" />
        <path d="M24 10v38l16 6V16z" :fill="`url(#${fill})`" />
        <path d="M46 20c0 6-7 14-7 14s-7-8-7-14a7 7 0 0 1 14 0z" fill="#ffd340" />
      </template>
    </g>
  </svg> -->
</template>
