import icons from './generated/icons.json';
export const fieldIcon=(name:'add'|'remove')=>'data:image/svg+xml,'+encodeURIComponent(icons[name].replace('fill="currentColor"','fill="#fff"'));
export const brandIcon=icons['type-hierarchy-sub'];
