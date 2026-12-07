#pragma once
#include "native.h"
#include <functional>
#include <set>

namespace native {
// Conservative, intraprocedural allocation-site analysis. Duplicate names are
// deliberately excluded rather than conflating bindings in nested scopes.
struct EscapePlan {
    std::vector<int> allocations, declarations, local_returns;
    explicit EscapePlan(const Program& p)
        : allocations(p.expressions.size(), -1), declarations(p.statements.size(), -1),
          local_returns(p.expressions.size(), -1) {
        struct Use { int id, parent, child, statement; };
        for (size_t function = 0; function < p.user_functions.size(); ++function) {
            const auto& f = p.user_functions[function];
            std::map<std::string, int> counts, types, declared;
            std::map<std::string, std::vector<Use>> uses;
            std::vector<int> statements;
            for (const auto& name : f.names) ++counts[name];
            for (const auto& name : f.captures) ++counts[name];
            for (size_t i = 0; i < f.names.size(); ++i) types[f.names[i]] = f.types[i];
            std::function<void(int)> visit_statement;
            std::function<void(int,int,int,int)> visit_expression;
            visit_expression = [&](int id, int parent, int child, int statement) {
                const auto& e = p.expressions.at(id);
                if (e.kind == Name && e.space.empty()) uses[e.text].push_back({id,parent,child,statement});
                for (size_t i = 0; i < e.children.size(); ++i)
                    visit_expression(e.children[i], id, (int)i, statement);
            };
            visit_statement = [&](int id) {
                const auto& st = p.statements.at(id); statements.push_back(id);
                if (!st.name.empty() && (st.kind == Declare || st.kind == For)) {
                    ++counts[st.name]; types[st.name] = st.type;
                    if (st.kind == Declare) declared[st.name] = id;
                }
                for (size_t i = 0; i < st.expressions.size(); ++i)
                    visit_expression(st.expressions[i], -1, (int)i, id);
                for (int child : st.children) visit_statement(child);
            };
            visit_statement(f.body);
            std::function<int(int,int)> expression_type = [&](int id, int depth) -> int {
                if (depth > 64) return 0;
                const auto& e = p.expressions.at(id);
                if (e.kind == String || e.kind == StringRef || e.kind == ToString) return N_STRING;
                if (e.kind == Number) return N_DOUBLE;
                if (e.kind == Name) { auto it = types.find(e.text); return e.space.empty() && it != types.end() ? it->second : 0; }
                if (e.kind == Cast) return e.aux;
                if (e.kind == Not || e.kind == IsNullValue || e.kind == IsAValue) return N_BOOL;
                if (e.kind == Random) return N_INT;
                if (e.kind == UserCall) return p.user_functions.at(e.aux).type;
                if (e.kind == Call) { auto it = functions.find(e.text); return it == functions.end() ? 0 : it->second.result_type; }
                if (e.kind == NewObject) return e.aux;
                if (e.kind == Binary) {
                    int a = expression_type(e.children[0],depth+1), b = expression_type(e.children[1],depth+1);
                    bool sa = a >= 1 && (a <= N_STRING || a == N_LONG);
                    bool sb = b >= 1 && (b <= N_STRING || b == N_LONG);
                    return sa && sb ? (e.aux >= 9 ? N_BOOL : std::max(a,b)) : 0;
                }
                if (e.kind == Member) {
                    int type = expression_type(e.children[0],depth+1);
                    if (type >= 6 && type != AnyValue && (size_t)(type-6) < p.object_types.size())
                        for (const auto& field : p.object_types[type-6].fields) if (field.name == e.text) return field.type;
                }
                return 0;
            };
            auto scalar = [&](int id) { int type = expression_type(id,0); return type >= 1 && (type <= N_STRING || type == N_LONG); };
            // A by-value Struct parameter is already private to this call.
            // Its final return can transfer that copy just like a local.
            for (size_t i=0;i<f.names.size();++i) {
                int type=f.types[i];const auto& name=f.names[i];
                if(counts[name]!=1||type<6||type==AnyValue||type==N_LONG||p.object_types.at(type-6).is_class)continue;
                if(f.type!=type&&f.type!=AnyValue)continue;
                for(const auto& use:uses[name])if(use.parent<0&&p.statements[use.statement].kind==Return)
                    local_returns[use.id]=(int)function;
            }
            for (const auto& local : declared) {
                const auto& name = local.first; int declaration = local.second;
                const auto& variable = p.statements[declaration]; int type = variable.type;
                if (counts[name] != 1 || !variable.expressions.empty() || type == AnyValue || type == N_LONG || type < 6) continue;
                bool record = !p.object_types.at(type-6).is_class;
                if (!record && type != ListType && type != MapType) continue;
                bool escapes = false; std::vector<int> sites;
                for (const auto& use : uses[name]) {
                    const auto& statement = p.statements[use.statement];
                    if (record && use.parent < 0 && statement.kind == Return && (f.type == type || f.type == AnyValue))
                        local_returns[use.id] = (int)function;
                    if (use.parent < 0 && statement.kind == Assign && use.child == 0 && statement.name == "__init:" + name) {
                        const auto& value = p.expressions.at(statement.expressions.at(1));
                        bool fresh = record ? value.kind == NewObject && value.aux == type
                            : value.kind == Collection && value.aux == (type == ListType ? MakeList : MakeMap);
                        if (!fresh) { escapes = true; continue; }
                        if (!record) for (int child : value.children) if (!scalar(child)) escapes = true;
                        sites.push_back(statement.expressions[1]); continue;
                    }
                    if (use.parent >= 0) {
                        const auto& parent = p.expressions[use.parent];
                        if (record && parent.kind == Member && use.child == 0) continue;
                        if (parent.kind == ToString || parent.kind == IsNullValue || parent.kind == IsAValue) continue;
                        if (!record && parent.kind == Collection && use.child == 0) {
                            bool compatible = type == ListType ? parent.aux >= ListGet && parent.aux <= ListSize
                                                              : parent.aux >= MapGet && parent.aux <= MapSize;
                            if (compatible) {
                                if (parent.aux == ListPush && !scalar(parent.children.at(1))) escapes = true;
                                if ((parent.aux == ListSet || parent.aux == MapSet) && !scalar(parent.children.at(2))) escapes = true;
                                continue;
                            }
                        }
                    }
                    // Returns, aliases, captures, stores, unknown/native calls,
                    // rebindings and ambiguous uses retain ordinary GC storage.
                    escapes = true;
                }
                if (!escapes) {
                    declarations[declaration] = (int)function;
                    for (int id : sites) allocations[id] = (int)function;
                }
            }
        }
    }
};
}
