Implements common file operations. The SD API does not support a current directory, so cd and pwd are simulated: relative file names (also `.`, `..`, `./` and `../`) are resolved against the current directory, which is shared by all sessions.

Linux style commands, registered with `addCommands()`:

  - __ls__ [DIRECTORY]: List directory contents (hidden files are not displayed)
  - __cat__ FILENAME: Display file contents
  - __mv__ SOURCE DESTINATION: Move/rename files (the destination must not exist)
  - __cp__ SOURCE DESTINATION: Copy files
  - __rm__ [-r] FILENAME: Remove files; use -r to remove directories with their content
  - __mkdir__ DIRECTORY: Create directories
  - __df__: Show disk space information
  - __touch__ FILENAME: Create empty files or update timestamps of existing files (w/o changing the content)
  - __write__ FILENAME TEXT...: Write text to files: each parameter is written as a separate line; use quotes for text with spaces
  - __head__ [-n LINES] FILENAME: Display the first lines (default 10) of a file
  - __cd__ DIRECTORY: Change the current directory
  - __pwd__: Print the current directory

Windows style commands, registered with `addCommandsWindows()`:

  - __dir__ (= ls), __type__ (= cat), __move__ (= mv), __copy__ (= cp), __del__ (= rm), __chkdsk__ (= df)
  - __mkdir__, __touch__, __write__, __head__, __cd__ and __pwd__ are the same as above

The maximum length of the file names in the ls output can be defined with `setMaxFileLength()` (default 60).
