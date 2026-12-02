module.exports = {
  flowFile: "flows.json",
  flowFilePretty: true,
  uiPort: process.env.PORT || 1880,
  contextStorage: {
    default: {
      module: "localfilesystem"
    }
  },
  functionExternalModules: false,
  editorTheme: {
    projects: {
      enabled: false
    }
  }
};
