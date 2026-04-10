# MP3 Tag Reader and Editor

# Description
A systems-level C project designed to interact with MP3 file metadata. This tool parses ID3v2 tags to extract track information and allows users to modify tags like Title, Artist, and Album directly within the binary file.

# Features
- Tag Extraction : Reads and displays ID3v2.3/2.4 headers (Title, Artist, Album, Year, Content Type, and Comments).
- Tag Editing : Modifies specific metadata frames within the MP3 file.
- Data Integrity : Includes a backup feature to protect the original audio file during the editing process.
- Protocol Parsing : Handles "sync-safe" integer conversions and frame-header identification.

# Technical Skills
- Binary File Parsing
- Dynamic Memory Management ('malloc', 'memcpy')
- ID3v2 Standard Implementation
- Buffer and Offset Handling
