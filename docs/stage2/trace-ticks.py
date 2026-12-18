import gdb

observed = set()


class TickReturn(gdb.FinishBreakpoint):
    def __init__(self, process, caller, before):
        super().__init__(gdb.newest_frame(), internal=True)
        self.process = process
        self.caller = caller
        self.before = before

    def stop(self):
        charged = int(gdb.parse_and_eval("$a0"))
        expected = int(self.process != 0)
        if charged != expected:
            raise gdb.GdbError(f"{self.caller}: return={charged}, expected {expected}")
        if expected:
            after = int(self.process["runtime_ticks"])
            if after - self.before != 1:
                raise gdb.GdbError(f"{self.caller}: counter {self.before} -> {after}")
            print(f"PASS {self.caller} PID={int(self.process['pid'])} "
                  f"RUNNING counter={self.before}->{after}, return={charged}")
        else:
            print(f"PASS {self.caller} idle p=0 return={charged}")
        observed.add(self.caller)
        if len(observed) == 3:
            print("PASS user timer, kernel timer, and idle paths")
            return True
        return False


class TickEntry(gdb.Breakpoint):
    def stop(self):
        frame = gdb.newest_frame()
        process = frame.read_var("p")
        if int(process) == 0:
            caller = frame.older().name() + " (idle)"
            before = 0
        else:
            if str(process["state"]) != "RUNNING":
                return False
            caller = frame.older().name()
            before = int(process["runtime_ticks"])
        if caller not in observed:
            TickReturn(process, caller, before)
        return False


TickEntry("account_runtime_tick", internal=True)
