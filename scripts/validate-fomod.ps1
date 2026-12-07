# Validates a FOMOD ModuleConfig.xml against an XSD with .NET's validator, the same
# engine Vortex's fomod-installer uses. Use Nexus's own XmlScript5.0.xsd:
#   https://github.com/Nexus-Mods/fomod-installer/blob/master/src/InstallScripting/XmlScript/Schemas/XmlScript5.0.xsd
param([string]$Xsd, [string]$Xml)
$ErrorActionPreference = 'Stop'
$errors = [System.Collections.Generic.List[string]]::new()
$settings = [System.Xml.XmlReaderSettings]::new()
$settings.ValidationType = [System.Xml.ValidationType]::Schema
$settings.ValidationFlags = [System.Xml.Schema.XmlSchemaValidationFlags]::ReportValidationWarnings
$null = $settings.Schemas.Add($null, $Xsd)
$settings.add_ValidationEventHandler({
    param($s, $e)
    $errors.Add(("{0} line {1} pos {2}: {3}" -f $e.Severity, $e.Exception.LineNumber, $e.Exception.LinePosition, $e.Message))
})
$reader = [System.Xml.XmlReader]::Create($Xml, $settings)
while ($reader.Read()) { }
$reader.Close()
if ($errors.Count) { $errors; exit 1 } else { "VALID: $Xml" }
