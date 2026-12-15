
#include <stdint.h>

#include "shell.hpp"
#include "../../kernel/core/console.hpp"
#include "../../kernel/include/atl2s/keyboard.hpp"
#include "../../kernel/drivers/storage/a2fs.hpp"
#include "../../kernel/drivers/storage/ata_pio.hpp"

static char line[256];
static char file_buffer[4096];

static bool shell_equal(const char* a, const char* b)
{
    while (*a && *b && *a == *b)
    {
        ++a;
        ++b;
    }

    return *a == 0 && *b == 0;
}

static bool shell_starts_with(
    const char* text,
    const char* prefix
)
{
    while (*prefix)
    {
        if (*text != *prefix)
            return false;

        ++text;
        ++prefix;
    }

    return true;
}

static void shell_prompt(const char* edition)
{
    console_write("ATL2S ");
    console_write(edition);

    if (ATL2S::A2FS::is_mounted())
    {
        console_write(":");
        console_write(ATL2S::A2FS::current_path());
    }

    console_write("> ");
}

static void print_status(ATL2S::A2FS::Status status)
{
    if (status == ATL2S::A2FS::Status::OK)
    {
        console_write("OK\n");
    }
    else
    {
        console_write("Error: ");
        console_write(ATL2S::A2FS::status_string(status));
        console_put('\n');
    }
}

static void execute_read(const char* filename)
{
    uint64_t bytes_read = 0;

    ATL2S::A2FS::Status status = ATL2S::A2FS::read(
        filename,
        file_buffer,
        sizeof(file_buffer) - 1,
        &bytes_read
    );

    if (status != ATL2S::A2FS::Status::OK)
    {
        print_status(status);
        return;
    }

    file_buffer[bytes_read] = 0;

    console_write(file_buffer);

    if (!bytes_read || file_buffer[bytes_read - 1] != '\n')
        console_put('\n');
}

static void execute_write(char* arguments)
{
    char* filename = arguments;

    while (*arguments && *arguments != ' ')
        ++arguments;

    if (!*arguments)
    {
        console_write("Usage: write filename text\n");
        return;
    }

    *arguments++ = 0;

    if (!*filename || !*arguments)
    {
        console_write("Usage: write filename text\n");
        return;
    }

    uint32_t length = 0;

    while (arguments[length])
        ++length;

    print_status(ATL2S::A2FS::write(
        filename,
        arguments,
        length
    ));
}

static void execute_path_command(
    const char* command_name,
    const char* path,
    ATL2S::A2FS::Status (*operation)(const char*)
)
{
    if (!path || !*path)
    {
        console_write("Usage: ");
        console_write(command_name);
        console_write(" path\n");
        return;
    }

    print_status(operation(path));
}

static void execute_ls(const char* path)
{
    uint64_t bytes_written = 0;

    ATL2S::A2FS::Status status = ATL2S::A2FS::list(
        path && *path ? path : ".",
        file_buffer,
        sizeof(file_buffer),
        &bytes_written
    );

    if (status != ATL2S::A2FS::Status::OK)
    {
        print_status(status);
        return;
    }

    if (bytes_written)
        console_write(file_buffer);
}

static void execute_a2fs(char* arguments)
{
    if (shell_equal(arguments, "mount"))
    {
        if (ATL2S::A2FS::is_mounted())
        {
            console_write("A2FS is already mounted.\n");
            return;
        }

        ATL2S::Storage::BlockDevice* device =
            ATL2S::Storage::ata_pio_get_block_device();

        if (!device)
        {
            console_write("No ATA block device available.\n");
            return;
        }

        print_status(ATL2S::A2FS::mount(device));
        return;
    }

    if (shell_equal(arguments, "unmount"))
    {
        print_status(ATL2S::A2FS::unmount());
        return;
    }

    if (ATL2S::A2FS::is_mounted())
        console_write("A2FS 1.0: mounted\n");
    else
        console_write("A2FS 1.0: not mounted\n");

    console_write("Commands: a2fs mount, a2fs unmount\n");
}

static void shell_execute(
    char* command,
    const char* about,
    const char* version,
    ShellCallback halt,
    ShellCallback reboot
)
{
    if (shell_equal(command, "help"))
    {
        console_write(
            "ATL2S commands:\n"
            "\n"
            "  help                 Show commands\n"
            "  about                About this edition\n"
            "  version              Version information\n"
            "  clear                Clear the screen\n"
            "  echo TEXT            Print text\n"
            "\n"
            "  a2fs                 Filesystem status\n"
            "  a2fs mount           Mount A2FS\n"
            "  a2fs unmount         Unmount A2FS\n"
            "\n"
            "  ls [PATH]            List directory contents\n"
            "  pwd                  Show current directory\n"
            "  mkdir PATH           Create a directory\n"
            "  rmdir PATH           Remove an empty directory\n"
            "  rmfil PATH           Delete a file\n"
            "  cd PATH              Change directory\n"
            "\n"
            "  read PATH            Read a file\n"
            "  write PATH TEXT      Create or overwrite a file\n"
            "\n"
            "  halt                 Halt the system\n"
            "  reboot               Reboot the system\n"
        );
    }
    else if (shell_equal(command, "about"))
    {
        console_write(about);
        console_put('\n');
    }
    else if (shell_equal(command, "version"))
    {
        console_write(version);
        console_put('\n');
    }
    else if (shell_equal(command, "clear"))
    {
        console_clear();
    }
    else if (shell_equal(command, "pwd"))
    {
        if (!ATL2S::A2FS::is_mounted())
        {
            console_write("A2FS is not mounted.\n");
        }
        else
        {
            console_write(ATL2S::A2FS::current_path());
            console_put('\n');
        }
    }
    else if (shell_equal(command, "ls"))
    {
        execute_ls(".");
    }
    else if (shell_starts_with(command, "ls "))
    {
        execute_ls(command + 3);
    }
    else if (shell_equal(command, "a2fs"))
    {
        execute_a2fs(const_cast<char*>(""));
    }
    else if (shell_starts_with(command, "a2fs "))
    {
        execute_a2fs(command + 5);
    }
    else if (shell_starts_with(command, "read "))
    {
        execute_read(command + 5);
    }
    else if (shell_starts_with(command, "write "))
    {
        execute_write(command + 6);
    }
    else if (shell_starts_with(command, "mkdir "))
    {
        execute_path_command(
            "mkdir",
            command + 6,
            ATL2S::A2FS::mkdir
        );
    }
    else if (shell_starts_with(command, "rmdir "))
    {
        execute_path_command(
            "rmdir",
            command + 6,
            ATL2S::A2FS::rmdir
        );
    }
    else if (shell_starts_with(command, "rmfil "))
    {
        execute_path_command(
            "rmfil",
            command + 6,
            ATL2S::A2FS::rmfil
        );
    }
    else if (shell_starts_with(command, "cd "))
    {
        execute_path_command(
            "cd",
            command + 3,
            ATL2S::A2FS::chdir
        );
    }
    else if (shell_equal(command, "cd"))
    {
        print_status(ATL2S::A2FS::chdir("/"));
    }
    else if (shell_equal(command, "halt"))
    {
        if (halt)
            halt();
    }
    else if (shell_equal(command, "reboot"))
    {
        if (reboot)
            reboot();
    }
    else if (shell_starts_with(command, "echo "))
    {
        console_write(command + 5);
        console_put('\n');
    }
    else if (command[0])
    {
        console_write("Unknown command: ");
        console_write(command);
        console_put('\n');
    }
}

void shell_run(
    const char* edition,
    const char* about,
    const char* version,
    ShellCallback halt,
    ShellCallback reboot
)
{
    console_write("ATL2S ");
    console_write(edition);
    console_write(" command shell\n");

    console_write("Type 'help' for commands.\n\n");

    shell_prompt(edition);

    unsigned int length = 0;

    for (;;)
    {
        char c = keyboard_getchar();

        if (c == '\n' || c == '\r')
        {
            console_put('\n');

            line[length] = 0;

            shell_execute(
                line,
                about,
                version,
                halt,
                reboot
            );

            length = 0;
            shell_prompt(edition);
        }
        else if (c == '\b')
        {
            if (length > 0)
            {
                --length;
                line[length] = 0;
                console_put('\b');
            }
        }
        else if (c >= 32 && c < 127)
        {
            if (length < sizeof(line) - 1)
            {
                line[length++] = c;
                line[length] = 0;
                console_put(c);
            }
        }
    }
}
