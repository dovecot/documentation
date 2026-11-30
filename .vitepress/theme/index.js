import DefaultTheme from 'vitepress/theme'
import DovecotLayout from './components/DovecotLayout.vue'
import './custom.css'

export default {
	extends: DefaultTheme,
	Layout: DovecotLayout
}
