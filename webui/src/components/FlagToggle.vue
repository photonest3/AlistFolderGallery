<template>
  <div class="flag-row">
    <div class="info">
      <div class="name">{{ flag.name }}</div>
      <div class="desc">{{ flag.description }}</div>
    </div>
    <div class="state">{{ modelValue ? '已启用' : '默认' }}</div>
    <label class="switch">
      <input type="checkbox" :checked="modelValue" @change="$emit('update:modelValue', $event.target.checked)" />
      <span class="slider"></span>
    </label>
  </div>
</template>

<script setup>
defineProps({ flag: { type: Object, required: true }, modelValue: Boolean })
defineEmits(['update:modelValue'])
</script>
