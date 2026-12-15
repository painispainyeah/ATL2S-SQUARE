#include <stdint.h>
#include <stddef.h>

#include "shell.hpp"
#include "copy.hpp"
#include "../../kernel/core/console.hpp"
#include "../../kernel/include/atl2s/keyboard.hpp"
#include "../../kernel/drivers/storage/a2fs.hpp"
#include "../../kernel/drivers/storage/ata_pio.hpp"
#include "../../kernel/include/atl2s/ring3.hpp"

namespace
{
constexpr uint32_t LINE_CAPACITY = 256;
constexpr uint32_t FILE_CAPACITY = 4096;
constexpr uint32_t COPY_CAPACITY = 256 * 1024;
constexpr uint32_t DELETE_CAPACITY = 64;
constexpr uint32_t PATH_CAPACITY = 256;

char line[LINE_CAPACITY];
char file_buffer[FILE_CAPACITY + 1];
uint8_t copy_buffer[COPY_CAPACITY];
char delete_paths[DELETE_CAPACITY][PATH_CAPACITY];
bool delete_is_directory[DELETE_CAPACITY];
char delete_listing[FILE_CAPACITY + 1];

uint32_t string_length(const char* value)
{
    uint32_t length = 0;
    if (!value) return 0;
    while (value[length]) ++length;
    return length;
}

bool string_equal(const char* a, const char* b)
{
    if (!a || !b) return false;
    while (*a && *b && *a == *b) { ++a; ++b; }
    return *a == *b;
}

bool starts_with(const char* value, const char* prefix)
{
    while (*prefix)
    {
        if (*value++ != *prefix++) return false;
    }
    return true;
}

void string_copy(char* destination, const char* source)
{
    while (*source) *destination++ = *source++;
    *destination = 0;
}

void print_status(ATL2S::A2FS::Status status)
{
    if (status == ATL2S::A2FS::Status::OK)
    {
        console_write("OK\n");
        return;
    }
    console_write("Error: ");
    console_write(ATL2S::A2FS::status_string(status));
    console_put('\n');
}

void shell_prompt(const char* edition)
{
    console_write("ATL2S ");
    console_write(edition);
    if (ATL2S::A2FS::is_mounted())
    {
        console_put(':');
        console_write(ATL2S::A2FS::current_path());
    }
    console_write("> ");
}

void trim_left(char*& text)
{
    while (*text == ' ' || *text == '\t') ++text;
}

void trim_right(char* text)
{
    uint32_t length = string_length(text);
    while (length && (text[length - 1] == ' ' || text[length - 1] == '\t'))
        text[--length] = 0;
}

// Convert a relative or absolute path into a canonical absolute path.
// This is used for deletion safety checks, not as a replacement for A2FS resolution.
bool normalize_path(const char* input, char* output)
{
    if (!input || !*input || !output) return false;

    char result[PATH_CAPACITY];
    const char* base = input[0] == '/' ? "/" : ATL2S::A2FS::current_path();
    uint32_t length = string_length(base);
    if (length >= PATH_CAPACITY) return false;
    string_copy(result, base);

    const char* cursor = input;
    while (*cursor)
    {
        while (*cursor == '/') ++cursor;
        if (!*cursor) break;
        char component[PATH_CAPACITY];
        uint32_t count = 0;
        while (*cursor && *cursor != '/')
        {
            if (count + 1 >= PATH_CAPACITY) return false;
            component[count++] = *cursor++;
        }
        component[count] = 0;
        if (!count || string_equal(component, ".")) continue;
        if (string_equal(component, ".."))
        {
            length = string_length(result);
            if (length > 1)
            {
                while (length > 1 && result[length - 1] != '/')
                    result[--length] = 0;
                if (length > 1) result[--length] = 0;
                if (!length) { result[0] = '/'; result[1] = 0; }
            }
            continue;
        }
        length = string_length(result);
        bool separator = !(length == 1 && result[0] == '/');
        uint32_t component_length = string_length(component);
        if (length + (separator ? 1 : 0) + component_length >= PATH_CAPACITY)
            return false;
        if (separator) result[length++] = '/';
        for (uint32_t i = 0; i < component_length; ++i)
            result[length++] = component[i];
        result[length] = 0;
    }
    string_copy(output, result);
    return true;
}

bool is_current_or_parent(const char* absolute_path)
{
    const char* current = ATL2S::A2FS::current_path();
    if (string_equal(absolute_path, "/") || string_equal(absolute_path, current))
        return true;
    if (string_equal(current, "/")) return false;
    uint32_t target_length = string_length(absolute_path);
    uint32_t current_length = string_length(current);
    if (target_length >= current_length) return false;
    for (uint32_t i = 0; i < target_length; ++i)
        if (absolute_path[i] != current[i]) return false;
    return current[target_length] == '/';
}

void execute_read(const char* path)
{
    if (!path || !*path) { console_write("Usage: read PATH\n"); return; }
    uint64_t bytes = 0;
    ATL2S::A2FS::Status status = ATL2S::A2FS::read(
        path, file_buffer, FILE_CAPACITY, &bytes);
    if (status != ATL2S::A2FS::Status::OK) { print_status(status); return; }
    file_buffer[bytes] = 0;
    console_write(file_buffer);
    if (!bytes || file_buffer[bytes - 1] != '\n') console_put('\n');
}

void execute_write(char* arguments)
{
    char* path = arguments;
    while (*arguments && *arguments != ' ' && *arguments != '\t') ++arguments;
    if (!*arguments) { console_write("Usage: write PATH TEXT\n"); return; }
    *arguments++ = 0;
    trim_left(arguments);
    if (!*path || !*arguments) { console_write("Usage: write PATH TEXT\n"); return; }
    print_status(ATL2S::A2FS::write(path, arguments, string_length(arguments)));
}

void execute_ls(const char* path)
{
    uint64_t bytes = 0;
    ATL2S::A2FS::Status status = ATL2S::A2FS::list(
        path && *path ? path : ".", file_buffer, FILE_CAPACITY, &bytes);
    if (status != ATL2S::A2FS::Status::OK) { print_status(status); return; }
    if (bytes) console_write(file_buffer);
}

void execute_a2fs(char* arguments)
{
    if (string_equal(arguments, "mount"))
    {
        if (ATL2S::A2FS::is_mounted())
        { console_write("A2FS is already mounted.\n"); return; }
        ATL2S::Storage::BlockDevice* device =
            ATL2S::Storage::ata_pio_get_block_device();
        if (!device) { console_write("No ATA block device available.\n"); return; }
        print_status(ATL2S::A2FS::mount(device));
        return;
    }
    if (string_equal(arguments, "unmount"))
    { print_status(ATL2S::A2FS::unmount()); return; }
    console_write(ATL2S::A2FS::is_mounted()
        ? "A2FS 1.0: mounted\n" : "A2FS 1.0: not mounted\n");
    console_write("Commands: a2fs mount, a2fs unmount\n");
}

void execute_copy(char* arguments)
{
    char* source = arguments;
    while (*arguments && *arguments != ' ' && *arguments != '\t') ++arguments;
    if (!*arguments) { console_write("Usage: cpy SOURCE DESTINATION\n"); return; }
    *arguments++ = 0;
    trim_left(arguments);
    trim_right(arguments);
    if (!*source || !*arguments) { console_write("Usage: cpy SOURCE DESTINATION\n"); return; }
    uint64_t copied = 0;
    ATL2S::A2FS::Status status = ATL2S::Shell::copy_file(
        source, arguments, copy_buffer, sizeof(copy_buffer), &copied);
    if (status != ATL2S::A2FS::Status::OK) { print_status(status); return; }
    console_write("Copied ");
    // Small integer formatter, avoiding libc in the freestanding kernel.
    char digits[21];
    uint32_t count = 0;
    do { digits[count++] = (char)('0' + copied % 10); copied /= 10; } while (copied && count < sizeof(digits));
    while (count) console_put(digits[--count]);
    console_write(" bytes.\n");
}

bool append_child_path(const char* parent, const char* child, char* output)
{
    uint32_t parent_length = string_length(parent);
    uint32_t child_length = string_length(child);
    bool separator = !(parent_length == 1 && parent[0] == '/');
    if (parent_length + (separator ? 1 : 0) + child_length >= PATH_CAPACITY)
        return false;
    string_copy(output, parent);
    uint32_t offset = parent_length;
    if (separator) output[offset++] = '/';
    for (uint32_t i = 0; i < child_length; ++i) output[offset++] = child[i];
    output[offset] = 0;
    return true;
}

// Collect the complete tree before deleting anything. This avoids leaving a
// half-deleted tree merely because the bounded work queue ran out of entries.
ATL2S::A2FS::Status collect_tree(const char* root, uint32_t* count)
{
    *count = 1;
    string_copy(delete_paths[0], root);
    delete_is_directory[0] = true;

    for (uint32_t index = 0; index < *count; ++index)
    {
        if (!delete_is_directory[index]) continue;
        uint64_t bytes = 0;
        ATL2S::A2FS::Status status = ATL2S::A2FS::list(
            delete_paths[index], delete_listing, FILE_CAPACITY, &bytes);
        if (status != ATL2S::A2FS::Status::OK) return status;

        uint32_t offset = 0;
        while (offset < bytes)
        {
            char name[PATH_CAPACITY];
            uint32_t length = 0;
            while (offset < bytes && delete_listing[offset] != '\n')
            {
                if (length + 1 >= sizeof(name)) return ATL2S::A2FS::Status::PATH_TOO_LONG;
                name[length++] = delete_listing[offset++];
            }
            if (offset < bytes && delete_listing[offset] == '\n') ++offset;
            name[length] = 0;
            if (!length) continue;
            bool directory = name[length - 1] == '/';
            if (directory) name[--length] = 0;
            if (!length) continue;
            if (*count >= DELETE_CAPACITY) return ATL2S::A2FS::Status::DIRECTORY_FULL;
            if (!append_child_path(delete_paths[index], name, delete_paths[*count]))
                return ATL2S::A2FS::Status::PATH_TOO_LONG;
            delete_is_directory[*count] = directory;
            ++*count;
        }
    }
    return ATL2S::A2FS::Status::OK;
}

ATL2S::A2FS::Status remove_tree(const char* path)
{
    char absolute[PATH_CAPACITY];
    if (!normalize_path(path, absolute)) return ATL2S::A2FS::Status::PATH_TOO_LONG;
    if (is_current_or_parent(absolute)) return ATL2S::A2FS::Status::INVALID_ARGUMENT;

    uint32_t count = 0;
    ATL2S::A2FS::Status status = collect_tree(path, &count);
    if (status != ATL2S::A2FS::Status::OK) return status;

    // Files first, then directories in reverse discovery order.
    for (uint32_t i = 1; i < count; ++i)
    {
        if (!delete_is_directory[i])
        {
            status = ATL2S::A2FS::rmfil(delete_paths[i]);
            if (status != ATL2S::A2FS::Status::OK) return status;
        }
    }
    for (uint32_t i = count; i > 1; --i)
    {
        uint32_t index = i - 1;
        if (delete_is_directory[index])
        {
            status = ATL2S::A2FS::rmdir(delete_paths[index]);
            if (status != ATL2S::A2FS::Status::OK) return status;
        }
    }
    return ATL2S::A2FS::rmdir(path);
}

bool confirm_delete()
{
    console_write("Delete this directory and everything inside it? [y/N] ");
    char answer = keyboard_getchar();
    console_put(answer);
    console_put('\n');
    // Consume the remainder of the confirmation line if the user pressed Enter.
    if (answer != '\n' && answer != '\r')
    {
        char next;
        do { next = keyboard_getchar(); } while (next != '\n' && next != '\r');
    }
    return answer == 'y' || answer == 'Y';
}

void execute_rmdir(const char* path)
{
    if (!path || !*path) { console_write("Usage: rmdir PATH\n"); return; }
    char absolute[PATH_CAPACITY];
    if (!normalize_path(path, absolute)) { print_status(ATL2S::A2FS::Status::PATH_TOO_LONG); return; }
    if (is_current_or_parent(absolute))
    { console_write("Refusing to remove the root, current directory, or one of its parents.\n"); return; }

    ATL2S::A2FS::Status status = ATL2S::A2FS::rmdir(path);
    if (status == ATL2S::A2FS::Status::DIRECTORY_NOT_EMPTY)
    {
        if (!confirm_delete()) { console_write("Cancelled.\n"); return; }
        status = remove_tree(path);
    }
    print_status(status);
}

bool valid_application_name(const char* name)
{
    uint32_t length = string_length(name);
    if (!length || length > 50) return false;
    for (uint32_t i = 0; i < length; ++i)
    {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return false;
    }
    return true;
}

// Resolve the same two application forms as HYPER. SQUARE can verify that the
// A2EX file exists, but cannot load it until an i386 user-mode runtime exists.
bool try_execute_application(const char* name)
{
    char application_path[PATH_CAPACITY];
    bool explicit_path = starts_with(name, "./") || starts_with(name, "/") ||
        (string_length(name) > 5 &&
         string_equal(name + string_length(name) - 5, ".a2ex"));

    if (explicit_path)
    {
        if (string_length(name) >= sizeof(application_path))
        { console_write("Application path is too long.\n"); return true; }
        string_copy(application_path, name);
    }
    else
    {
        if (!valid_application_name(name)) return false;
        const char prefix[] = "/src/";
        const char suffix[] = ".a2ex";
        uint32_t length = 0;
        for (uint32_t i = 0; i < sizeof(prefix) - 1; ++i) application_path[length++] = prefix[i];
        for (uint32_t i = 0; name[i]; ++i) application_path[length++] = name[i];
        application_path[length++] = '/';
        for (uint32_t i = 0; name[i]; ++i) application_path[length++] = name[i];
        for (uint32_t i = 0; i < sizeof(suffix); ++i) application_path[length++] = suffix[i];
        if (length > sizeof(application_path))
        { console_write("Application path is too long.\n"); return true; }
    }

    uint64_t bytes = 0;
    ATL2S::A2FS::Status status = ATL2S::A2FS::read(
        application_path, copy_buffer, sizeof(copy_buffer), &bytes);
    if (status == ATL2S::A2FS::Status::FILE_NOT_FOUND) return false;
    if (status != ATL2S::A2FS::Status::OK)
    {
        if (status == ATL2S::A2FS::Status::FILE_TOO_LARGE)
            console_write("Application exceeds SQUARE's 256 KiB executable limit.\n");
        else print_status(status);
        return true;
    }
    uint32_t exit_code = 0;
    console_write("[A2EX] Loading i386 application: ");
    console_write(application_path);
    console_put('\n');
    if (!ATL2S::Arch::run_user_a2ex(copy_buffer, static_cast<uint32_t>(bytes), &exit_code))
        console_write("[A2EX] Invalid, incompatible, or unsupported i386 executable.\n");
    return true;
}

void execute_command(char* command, const char* about, const char* version,
                     ShellCallback halt, ShellCallback reboot)
{
    trim_left(command);
    trim_right(command);
    if (!*command) return;

    char* arguments = command;
    while (*arguments && *arguments != ' ' && *arguments != '\t') ++arguments;
    char* tail = arguments;
    if (*tail) { *tail++ = 0; trim_left(tail); }

    if (string_equal(command, "help"))
    {
        console_write(
            "ATL2S commands:\n\n"
            "  help                 Show commands\n"
            "  about                About this edition\n"
            "  version              Version information\n"
            "  clear                Clear the screen\n"
            "  echo TEXT            Print text\n\n"
            "  a2fs                 Filesystem status\n"
            "  a2fs mount           Mount A2FS\n"
            "  a2fs unmount         Unmount A2FS\n\n"
            "  ls [PATH]            List directory contents\n"
            "  pwd                  Show current directory\n"
            "  mkdir PATH           Create a directory\n"
            "  rmdir PATH           Remove directory (asks before recursive delete)\n"
            "  rmfil PATH           Delete a file\n"
            "  cd [PATH]            Change directory (default: /)\n\n"
            "  read PATH            Read a file (up to 4096 bytes)\n"
            "  write PATH TEXT      Create or overwrite a file\n"
            "  cpy SOURCE DEST      Copy a file (up to 64 KiB)\n\n"
            "  ./PROGRAM.a2ex       Run an i386 A2EX application in Ring 3\n"
            "  halt                 Halt the system\n"
            "  reboot               Reboot the system\n");
    }
    else if (string_equal(command, "about")) { console_write(about); console_put('\n'); }
    else if (string_equal(command, "version")) { console_write(version); console_put('\n'); }
    else if (string_equal(command, "clear")) console_clear();
    else if (string_equal(command, "echo")) { console_write(tail); console_put('\n'); }
    else if (string_equal(command, "pwd"))
    {
        if (!ATL2S::A2FS::is_mounted()) console_write("A2FS is not mounted.\n");
        else { console_write(ATL2S::A2FS::current_path()); console_put('\n'); }
    }
    else if (string_equal(command, "ls")) execute_ls(tail);
    else if (string_equal(command, "a2fs")) execute_a2fs(tail);
    else if (string_equal(command, "read")) execute_read(tail);
    else if (string_equal(command, "write")) execute_write(tail);
    else if (string_equal(command, "cpy")) execute_copy(tail);
    else if (string_equal(command, "mkdir"))
        print_status(*tail ? ATL2S::A2FS::mkdir(tail) : ATL2S::A2FS::Status::INVALID_ARGUMENT);
    else if (string_equal(command, "rmdir")) execute_rmdir(tail);
    else if (string_equal(command, "rmfil"))
        print_status(*tail ? ATL2S::A2FS::rmfil(tail) : ATL2S::A2FS::Status::INVALID_ARGUMENT);
    else if (string_equal(command, "cd"))
        print_status(ATL2S::A2FS::chdir(*tail ? tail : "/"));
    else if (string_equal(command, "halt")) { if (halt) halt(); }
    else if (string_equal(command, "reboot")) { if (reboot) reboot(); }
    else if (!try_execute_application(command))
    {
        console_write("Unknown command: ");
        console_write(command);
        console_put('\n');
    }
}
}

void shell_run(const char* edition, const char* about, const char* version,
               ShellCallback halt, ShellCallback reboot)
{
    console_write("ATL2S ");
    console_write(edition);
    console_write(" command shell\nType 'help' for commands.\n\n");
    shell_prompt(edition);
    uint32_t length = 0;
    for (;;)
    {
        char c = keyboard_getchar();
        if (c == '\n' || c == '\r')
        {
            console_put('\n');
            line[length] = 0;
            execute_command(line, about, version, halt, reboot);
            length = 0;
            shell_prompt(edition);
        }
        else if (c == '\b')
        {
            if (length) { --length; line[length] = 0; console_put('\b'); }
        }
        else if (c >= 32 && c < 127 && length < sizeof(line) - 1)
        {
            line[length++] = c;
            line[length] = 0;
            console_put(c);
        }
    }
}
